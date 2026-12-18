#include "MapCanvasImpl.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <future>
#include <mutex>
#include <atomic>
#include <map>
#include <numeric>
#include <string>
#include <thread>
#include <vector>
#include "base/base_api.h"

namespace baidu::rtos_map::base::app {
std::string getResPath();
std::string getAppCachePath();
}

namespace baidu::rtos_map::view {
namespace canvas_detail {
struct PointD {
    float x;
    float y;
};

struct ColorRGBA {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a;
};

struct CanvasState {
    TransformArray transform;
    std::string fillStyle;
    std::string strokeStyle;
    float lineWidth;
    float globalAlpha;
    std::vector<float> lineDash;
    std::string textAlign;
    std::string textBaseline;
};

struct PathSubpath {
    std::vector<PointD> points;
    bool closed{false};
};

static std::map<SDL_Renderer*, std::map<std::string, SDL_Texture*>> g_texture_cache;
static std::map<MapCanvasImpl*, std::vector<PathSubpath>> g_path_subpaths;
static std::map<MapCanvasImpl*, std::vector<CanvasState>> g_state_stack;
static std::map<int, TTF_Font*> g_font_cache;
static bool g_ttf_inited = false;

static std::thread::id g_main_thread_id;
static bool g_main_thread_id_set = false;

// 由 main.cpp 显式设置，确保是 SDL 主线程
void SetMainThreadIdFromMainThread() {
    if (!g_main_thread_id_set) {
        g_main_thread_id = std::this_thread::get_id();
        g_main_thread_id_set = true;
    }
}

static void WarnIfNotMainThread(const char* func) {
    if (!g_main_thread_id_set) {
        return;
    }
    if (std::this_thread::get_id() == g_main_thread_id) {
        return;
    }
    static std::atomic<int> warn_cnt{0};
    int cur = warn_cnt.fetch_add(1);
    if (cur < 30) {
        std::fprintf(stderr, "[MapCanvasImpl][warn] %s called from non-main thread!\n", func);
    }
}

enum class CanvasSDLCommandType : uint8_t { kClear, kFillRect };

struct CanvasSDLCommand {
    CanvasSDLCommandType type{CanvasSDLCommandType::kClear};
    SDL_Renderer* renderer{nullptr};
    SDL_FRect rect{};
    ColorRGBA color{};
    // 不同方法需要不同 promise
    std::shared_ptr<std::promise<void>> done;
};

static std::mutex g_cmd_mtx;
static std::deque<CanvasSDLCommand> g_cmd_queue;

static void EnqueueCanvasSDLCommand(CanvasSDLCommand cmd) {
    std::lock_guard<std::mutex> lk(g_cmd_mtx);
    g_cmd_queue.emplace_back(std::move(cmd));
}

// 给主线程调用：在每帧渲染前把队列清空并执行 SDL 命令
void ProcessCanvasSDLCommands() {
    std::deque<CanvasSDLCommand> local;
    {
        std::lock_guard<std::mutex> lk(g_cmd_mtx);
        local.swap(g_cmd_queue);
    }
    for (auto& cmd : local) {
        if (!cmd.renderer) {
            if (cmd.done) cmd.done->set_value();
            continue;
        }
        switch (cmd.type) {
            case CanvasSDLCommandType::kClear: {
                SDL_SetRenderDrawBlendMode(cmd.renderer, SDL_BLENDMODE_NONE);
                SDL_SetRenderDrawColor(cmd.renderer, 0, 0, 0, 255);
                SDL_RenderClear(cmd.renderer);
                break;
            }
            case CanvasSDLCommandType::kFillRect: {
                SDL_SetRenderDrawBlendMode(cmd.renderer, SDL_BLENDMODE_NONE);
                SDL_SetRenderDrawColor(cmd.renderer, cmd.color.r, cmd.color.g, cmd.color.b, cmd.color.a);
                SDL_RenderFillRectF(cmd.renderer, &cmd.rect);
                break;
            }
        }
        if (cmd.done) cmd.done->set_value();
    }
}

static ColorRGBA ParseColor(const std::string& style, float alpha) {
    float a0 = std::clamp(alpha, 0.0f, 1.0f);
    ColorRGBA c{255, 255, 255, static_cast<Uint8>(a0 * 255.0)};

    // 支持：
    // - #RRGGBB
    // - #RRGGBBAA（VColor::toHex 输出）
    if (style.size() == 7 && style[0] == '#') {
        c.r = static_cast<Uint8>(std::stoi(style.substr(1, 2), nullptr, 16));
        c.g = static_cast<Uint8>(std::stoi(style.substr(3, 2), nullptr, 16));
        c.b = static_cast<Uint8>(std::stoi(style.substr(5, 2), nullptr, 16));
    } else if (style.size() == 9 && style[0] == '#') {
        c.r = static_cast<Uint8>(std::stoi(style.substr(1, 2), nullptr, 16));
        c.g = static_cast<Uint8>(std::stoi(style.substr(3, 2), nullptr, 16));
        c.b = static_cast<Uint8>(std::stoi(style.substr(5, 2), nullptr, 16));
        float a1 = static_cast<Uint8>(std::stoi(style.substr(7, 2), nullptr, 16)) / 255.0;
        c.a = static_cast<Uint8>(std::clamp(a0 * a1, 0.0f, 1.0f) * 255.0);
    }
    return c;
}

static PointD Apply(const TransformArray& t, float x, float y) {
    return PointD{
        t.a * x + t.c * y + t.e,
        t.b * x + t.d * y + t.f
    };
}

static TransformArray Mul(const TransformArray& l, const TransformArray& r) {
    return TransformArray{
        l.a * r.a + l.c * r.b,
        l.b * r.a + l.d * r.b,
        l.a * r.c + l.c * r.d,
        l.b * r.c + l.d * r.d,
        l.a * r.e + l.c * r.f + l.e,
        l.b * r.e + l.d * r.f + l.f
    };
}

static void FillSimplePolygonScanline(SDL_Renderer* renderer, const std::vector<PointD>& pts, const ColorRGBA& c,
                                      bool enable_debug_log, const char* debug_style) {
    if (!renderer || pts.size() < 3) {
        return;
    }
    float min_y = pts[0].y;
    float max_y = pts[0].y;
    for (const auto& p : pts) {
        min_y = std::min(min_y, p.y);
        max_y = std::max(max_y, p.y);
    }
    int y0 = static_cast<int>(std::ceil(min_y));
    int y1 = static_cast<int>(std::floor(max_y));
    if (y1 < y0) {
        return;
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);

    struct ScanInter {
        float x = 0.0;
        int winding_delta = 0;
    };
    std::vector<ScanInter> inters;
    inters.reserve(pts.size());
    int scan_lines = 0;
    int lines_with_pairs = 0;
    int min_intersections = 1 << 30;
    int max_intersections = 0;
    long long sum_intersections = 0;
    for (int y = y0; y <= y1; ++y) {
        // 2x 垂直子采样，降低扫描线台阶感
        for (int sy = 0; sy < 2; ++sy) {
            const float scan_y = static_cast<float>(y) + (sy == 0 ? 0.25 : 0.75);
            inters.clear();
        for (size_t i = 0, n = pts.size(); i < n; ++i) {
            const auto& a = pts[i];
            const auto& b = pts[(i + 1) % n];
            const bool cross = (a.y <= scan_y && b.y > scan_y) || (b.y <= scan_y && a.y > scan_y);
            if (!cross) {
                continue;
            }
            const float t = (scan_y - a.y) / (b.y - a.y);
                const int winding_delta = (b.y > a.y) ? 1 : -1;
                inters.push_back(ScanInter{a.x + t * (b.x - a.x), winding_delta});
        }
            scan_lines++;
            const int intersections = static_cast<int>(inters.size());
            min_intersections = std::min(min_intersections, intersections);
            max_intersections = std::max(max_intersections, intersections);
            sum_intersections += intersections;
            if (inters.size() < 2) {
                continue;
            }
            lines_with_pairs++;
            std::sort(inters.begin(), inters.end(),
                      [](const ScanInter& l, const ScanInter& r) { return l.x < r.x; });
            int winding = 0;
            for (size_t i = 0; i + 1 < inters.size(); ++i) {
                winding += inters[i].winding_delta;
                if (winding == 0) {
                    continue;
                }
                const float x0 = static_cast<float>(inters[i].x);
                const float x1 = static_cast<float>(inters[i + 1].x);
                // 子采样线半透明叠加，模拟轻量抗锯齿
                SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, static_cast<Uint8>(c.a / 2));
                SDL_RenderDrawLineF(renderer, x0, static_cast<float>(scan_y), x1, static_cast<float>(scan_y));
            }
        }
    }
    if (enable_debug_log) {
        static int s_fill_scan_dbg_count = 0;
        if (s_fill_scan_dbg_count < 40) {
            const float avg_intersections =
                scan_lines > 0 ? static_cast<float>(sum_intersections) / static_cast<float>(scan_lines) : 0.0;
            std::fprintf(stderr,
                         "[MapCanvasImpl][fill-scan][dbg] style=%s pts=%zu y=[%d,%d] scan=%d pairLines=%d "
                         "intersections(min/max/avg)=(%d/%d/%.2f)\n",
                         debug_style ? debug_style : "null", pts.size(), y0, y1, scan_lines, lines_with_pairs,
                         (min_intersections == (1 << 30) ? 0 : min_intersections), max_intersections,
                         avg_intersections);
            s_fill_scan_dbg_count++;
        }
    }
}

static void StrokeSegmentQuad(SDL_Renderer* renderer, const PointD& p0, const PointD& p1, float width,
                              const ColorRGBA& c) {
    if (!renderer || width <= 0.0f) {
        return;
    }
    const float dx = p1.x - p0.x;
    const float dy = p1.y - p0.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len <= 1e-6) {
        return;
    }
    const float nx = -dy / len;
    const float ny = dx / len;
    const float hw = static_cast<float>(width) * 0.5;
    const PointD v0{p0.x + nx * hw, p0.y + ny * hw};
    const PointD v1{p0.x - nx * hw, p0.y - ny * hw};
    const PointD v2{p1.x + nx * hw, p1.y + ny * hw};
    const PointD v3{p1.x - nx * hw, p1.y - ny * hw};

    SDL_Vertex vtx[4];
    vtx[0].position = SDL_FPoint{static_cast<float>(v0.x), static_cast<float>(v0.y)};
    vtx[1].position = SDL_FPoint{static_cast<float>(v1.x), static_cast<float>(v1.y)};
    vtx[2].position = SDL_FPoint{static_cast<float>(v2.x), static_cast<float>(v2.y)};
    vtx[3].position = SDL_FPoint{static_cast<float>(v3.x), static_cast<float>(v3.y)};
    vtx[0].color = vtx[1].color = vtx[2].color = vtx[3].color = SDL_Color{c.r, c.g, c.b, c.a};
    vtx[0].tex_coord = vtx[1].tex_coord = vtx[2].tex_coord = vtx[3].tex_coord = SDL_FPoint{0.0f, 0.0f};
    constexpr int idx[6] = {0, 1, 2, 2, 1, 3};
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderGeometry(renderer, nullptr, vtx, 4, idx, 6);
}

static void StrokeRoundDisc(SDL_Renderer* renderer, const PointD& center, float radius, const ColorRGBA& c) {
    if (!renderer || radius <= 0.0f) {
        return;
    }
    constexpr int kSegments = 16;
    SDL_Vertex vtx[kSegments + 2];
    int idx[(kSegments) * 3];
    vtx[0].position = SDL_FPoint{static_cast<float>(center.x), static_cast<float>(center.y)};
    vtx[0].color = SDL_Color{c.r, c.g, c.b, c.a};
    vtx[0].tex_coord = SDL_FPoint{0.0f, 0.0f};
    for (int i = 0; i <= kSegments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSegments);
        const float a = t * static_cast<float>(M_PI) * 2.0f;
        const float px = static_cast<float>(center.x) + std::cos(a) * radius;
        const float py = static_cast<float>(center.y) + std::sin(a) * radius;
        vtx[i + 1].position = SDL_FPoint{px, py};
        vtx[i + 1].color = SDL_Color{c.r, c.g, c.b, c.a};
        vtx[i + 1].tex_coord = SDL_FPoint{0.0f, 0.0f};
    }
    for (int i = 0; i < kSegments; ++i) {
        idx[i * 3 + 0] = 0;
        idx[i * 3 + 1] = i + 1;
        idx[i * 3 + 2] = i + 2;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderGeometry(renderer, nullptr, vtx, kSegments + 2, idx, kSegments * 3);
}

// 沿 p0->p1 按虚线样式绘制 "on" 子区间；dash_offset（输入输出）为跨 segment 传递的虚线相位，
// 以便同一 subpath 内的多个 segment 能连续、不重启地延续虚线节奏。
// pattern 要求非空且总长 > 0（调用方需保证），否则直接返回（避免死循环/除零）。
// round_cap：每个 dash 两端补圆帽；round_join：dash 跨过折点时在折点处补圆盘，
// 否则密集短 segment 各自画矩形、转角处缺角，长路线会呈现锯齿/毛刺状。
static void StrokeDashedSegment(SDL_Renderer* renderer, const PointD& p0, const PointD& p1, float width,
                                const ColorRGBA& c, const std::vector<float>& pattern, float& dash_offset,
                                bool round_cap, bool round_join) {
    const float dx = p1.x - p0.x;
    const float dy = p1.y - p0.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len <= 1e-6) {
        return;
    }
    const float ux = dx / len;
    const float uy = dy / len;
    const float pattern_len = std::accumulate(pattern.begin(), pattern.end(), 0.0f);
    if (pattern_len <= 1e-9) {
        return;
    }
    const float radius = width * 0.5f;
    // 亚像素虚线在屏幕上与实线无法区分；同时避免极小 pattern 产生百万级循环
    // （例如 {1e-5f, 1e-5f} 在 960px 线段上会尝试迭代近亿次）。与上面"全零退化为实线"保持一致。
    constexpr float kMinDashPatternLen = 0.01f;
    if (pattern_len < kMinDashPatternLen) {
        StrokeSegmentQuad(renderer, p0, p1, width, c);
        if (round_cap) {
            StrokeRoundDisc(renderer, p0, radius, c);
            StrokeRoundDisc(renderer, p1, radius, c);
        }
        dash_offset += len;
        return;
    }

    // 定位 dash_offset 落在 pattern 的哪一段，及该段内已消耗的长度。
    float phase = std::fmod(dash_offset, pattern_len);
    if (phase < 0.0) {
        phase += pattern_len;
    }
    size_t idx = 0;
    while (idx < pattern.size() && phase >= pattern[idx]) {
        phase -= pattern[idx];
        idx = (idx + 1) % pattern.size();
    }

    float travelled = 0.0;
    while (travelled < len) {
        const bool is_on = (idx % 2 == 0);
        const float remain_in_dash = pattern[idx] - phase;
        const float step = std::min(remain_in_dash, len - travelled);
        const float next_travelled = travelled + step;
        // step 为正是仍可能小于当前 float 的 ULP（如 pattern 含 1e-5 级元素、travelled 已到 256+），
        // 此时 travelled += step 不再推进，循环条件永远成立。剩余部分按实线画完并强制退出。
        if (step > 0.0f && next_travelled <= travelled) {
            const float remaining = len - travelled;
            if (remaining > 1e-6f) {
                const PointD rest_start{p0.x + ux * travelled, p0.y + uy * travelled};
                StrokeSegmentQuad(renderer, rest_start, p1, width, c);
                if (round_cap) {
                    StrokeRoundDisc(renderer, rest_start, radius, c);
                    StrokeRoundDisc(renderer, p1, radius, c);
                }
            }
            dash_offset += len;
            break;
        }
        if (is_on && step > 1e-9) {
            const PointD s0{p0.x + ux * travelled, p0.y + uy * travelled};
            const PointD s1{p0.x + ux * next_travelled, p0.y + uy * next_travelled};
            StrokeSegmentQuad(renderer, s0, s1, width, c);
            // 起点：phase==0 为 dash 新起点（帽），否则是从上一 segment 延续过来（折点连接）
            const bool starts_dash = phase <= 1e-9;
            // 终点：dash 在本 segment 内结束（帽），否则延续到下一 segment（折点连接）
            const bool ends_dash = remain_in_dash <= len - travelled;
            if (starts_dash ? round_cap : round_join) {
                StrokeRoundDisc(renderer, s0, radius, c);
            }
            if (ends_dash ? round_cap : round_join) {
                StrokeRoundDisc(renderer, s1, radius, c);
            }
        }
        travelled = next_travelled;
        phase += step;
        if (phase >= pattern[idx] - 1e-9) {
            phase = 0.0;
            idx = (idx + 1) % pattern.size();
        }
    }
    dash_offset += len;
}

static int ParseFontPx(const std::string& font_str, int fallback_px = 12) {
    auto px_pos = font_str.find("px");
    if (px_pos == std::string::npos || px_pos == 0) {
        return fallback_px;
    }
    size_t start = px_pos;
    while (start > 0 && (std::isdigit(static_cast<unsigned char>(font_str[start - 1])) || font_str[start - 1] == '.')) {
        --start;
    }
    if (start == px_pos) {
        return fallback_px;
    }
    float v = std::atof(font_str.substr(start, px_pos - start).c_str());
    if (v <= 0.0) {
        return fallback_px;
    }
    return std::max(1, static_cast<int>(std::lround(v)));
}

static TTF_Font* GetSimHeiFont(int px) {
    if (!g_ttf_inited) {
        if (TTF_Init() != 0) {
            std::fprintf(stderr, "[MapCanvasImpl][warn] TTF_Init failed: %s\n", TTF_GetError());
            return nullptr;
        }
        g_ttf_inited = true;
    }
    auto it = g_font_cache.find(px);
    if (it != g_font_cache.end()) {
        return it->second;
    }
    std::string font_path = baidu::rtos_map::base::BaseApi::GetInstance()->GetAppCachePath() + "/simhei.ttf";
    TTF_Font* font = TTF_OpenFont(font_path.c_str(), px);
    if (!font) {
        std::fprintf(stderr, "[MapCanvasImpl][warn] TTF_OpenFont failed: %s path=%s\n", TTF_GetError(), font_path.c_str());
        return nullptr;
    }
    g_font_cache[px] = font;
    return font;
}

static SDL_FPoint ComputeAlignedTextPos(float x, float y, int text_w, int text_h,
                                        const std::string& text_align,
                                        const std::string& text_baseline) {
    float fx = static_cast<float>(x);
    float fy = static_cast<float>(y);

    if (text_align == "center") {
        fx -= static_cast<float>(text_w) * 0.5f;
    } else if (text_align == "right" || text_align == "end") {
        fx -= static_cast<float>(text_w);
    }

    if (text_baseline == "top" || text_baseline == "hanging") {
        // fy unchanged
    } else if (text_baseline == "middle") {
        fy -= static_cast<float>(text_h) * 0.5f;
    } else if (text_baseline == "bottom" || text_baseline == "ideographic") {
        fy -= static_cast<float>(text_h);
    } else { // alphabetic/default
        fy -= static_cast<float>(text_h) * 0.8f;
    }
    return SDL_FPoint{fx, fy};
}
} // namespace canvas_detail

// 让下面的 MapCanvasImpl 成员函数能直接使用 canvas_detail 里的工具/状态
using namespace canvas_detail;

MapCanvasImpl::MapCanvasImpl()
    : fillStyle_("#000000"), strokeStyle_("#000000"), lineWidth_(1.0), lineCap_("butt"),
      lineJoin_("miter"), globalAlpha_(1.0), font_("12px sans-serif"), textAlign_("left"),
      textBaseline_("alphabetic"), shadowOffsetX_(0.0), shadowOffsetY_(0.0), shadowBlur_(0.0),
      shadowColor_("#000000"), globalCompositeOperation_("source-over"), canvas_(nullptr),
      transform_{1.0, 0.0, 0.0, 1.0, 0.0, 0.0} {}

MapCanvasImpl::~MapCanvasImpl() = default;

void MapCanvasImpl::setFillStyle(const std::string& style) { fillStyle_ = style; }
void MapCanvasImpl::setStrokeStyle(const std::string& style) { strokeStyle_ = style; }
std::string MapCanvasImpl::getFillStyle() const { return fillStyle_; }
std::string MapCanvasImpl::getStrokeStyle() const { return strokeStyle_; }
void MapCanvasImpl::setLineWidth(float width) { lineWidth_ = width; }
float MapCanvasImpl::getLineWidth() const { return lineWidth_; }
void MapCanvasImpl::setLineCap(const std::string& cap) { lineCap_ = cap; }
void MapCanvasImpl::setLineDash(const std::vector<float>& segments) {
    // 校验：任意负数/非有限值都视为非法输入，整体忽略（保持原有 lineDash_ 不变），与 Canvas 规范一致。
    for (float v : segments) {
        if (!std::isfinite(v) || v < 0.0) {
            return;
        }
    }
    lineDash_ = segments;
    // 奇数长度数组按规范拼接自身，规整为偶数长度，stroke() 消费时无需再判断奇偶。
    if (lineDash_.size() % 2 != 0) {
        lineDash_.insert(lineDash_.end(), lineDash_.begin(), lineDash_.end());
    }
}
std::string MapCanvasImpl::getLineCap() const { return lineCap_; }
void MapCanvasImpl::setLineJoin(const std::string& join) { lineJoin_ = join; }
std::string MapCanvasImpl::getLineJoin() const { return lineJoin_; }
void MapCanvasImpl::setGlobalAlpha(float alpha) { globalAlpha_ = alpha; }
float MapCanvasImpl::getGlobalAlpha() const { return globalAlpha_; }
void MapCanvasImpl::setFont(const std::string& font) { font_ = font; }
std::string MapCanvasImpl::getFont() const { return font_; }
void MapCanvasImpl::setTextAlign(const std::string& align) { textAlign_ = align; }
std::string MapCanvasImpl::getTextAlign() const { return textAlign_; }
void MapCanvasImpl::setTextBaseline(const std::string& baseline) { textBaseline_ = baseline; }
std::string MapCanvasImpl::getTextBaseline() const { return textBaseline_; }

void MapCanvasImpl::save() {
    g_state_stack[this].push_back(CanvasState{transform_, fillStyle_, strokeStyle_, lineWidth_, globalAlpha_, lineDash_, textAlign_, textBaseline_});
}

void MapCanvasImpl::restore() {
    auto& stack = g_state_stack[this];
    if (stack.empty()) {
        return;
    }
    auto s = stack.back();
    stack.pop_back();
    transform_ = s.transform;
    fillStyle_ = s.fillStyle;
    strokeStyle_ = s.strokeStyle;
    lineWidth_ = s.lineWidth;
    globalAlpha_ = s.globalAlpha;
    lineDash_ = s.lineDash;
    textAlign_ = s.textAlign;
    textBaseline_ = s.textBaseline;
}

void MapCanvasImpl::scale(float x, float y) { transform_ = Mul(transform_, TransformArray{x, 0, 0, y, 0, 0}); }
void MapCanvasImpl::rotate(float angle) {
    float c = std::cos(angle);
    float s = std::sin(angle);
    transform_ = Mul(transform_, TransformArray{c, s, -s, c, 0, 0});
}
void MapCanvasImpl::translate(float x, float y) { transform_ = Mul(transform_, TransformArray{1, 0, 0, 1, x, y}); }
void MapCanvasImpl::transform(float a, float b, float c, float d, float e, float f) { transform_ = Mul(transform_, TransformArray{a, b, c, d, e, f}); }
void MapCanvasImpl::setTransform(float a, float b, float c, float d, float e, float f) { transform_ = TransformArray{a, b, c, d, e, f}; }

void MapCanvasImpl::rect(float x, float y, float width, float height) {
    beginPath();
    moveTo(x, y);
    lineTo(x + width, y);
    lineTo(x + width, y + height);
    lineTo(x, y + height);
    closePath();
}

void MapCanvasImpl::fillRect(float x, float y, float width, float height) {
    WarnIfNotMainThread("fillRect");
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    if (!renderer) {
        return;
    }
    auto c = ParseColor(fillStyle_, globalAlpha_);
    // 背景覆盖必须是”不透明覆盖”，避免 clear 时 alpha=0 导致合成异常
    // 背景层按屏幕坐标绘制，避免受世界变换影响导致偏移；通过比较画布尺寸识别背景绘制
    constexpr float kFloatCompareEpsilon = 1e-6;
    const auto nearly_equal = [](float lhs, float rhs, float epsilon) {
        return std::abs(lhs - rhs) <= epsilon;
    };
    const bool is_background_fill =
        (nearly_equal(x, 0.0, kFloatCompareEpsilon) && nearly_equal(y, 0.0, kFloatCompareEpsilon) &&
         nearly_equal(width, static_cast<float>(canvas_width_), kFloatCompareEpsilon) &&
         nearly_equal(height, static_cast<float>(canvas_height_), kFloatCompareEpsilon));
    auto p0 = is_background_fill ? PointD{x, y} : Apply(transform_, x, y);
    auto p1 = is_background_fill ? PointD{x + width, y + height} : Apply(transform_, x + width, y + height);
    SDL_FRect r{static_cast<float>(std::min(p0.x, p1.x)), static_cast<float>(std::min(p0.y, p1.y)),
                static_cast<float>(std::abs(p1.x - p0.x)), static_cast<float>(std::abs(p1.y - p0.y))};
    static int debug_fill_rect_cnt = 0;
    if (debug_fill_rect_cnt < 8) {
        std::fprintf(stderr,
                     "[MapCanvasImpl][dbg] fillRect style=%s rgba=(%u,%u,%u,%u) rect=(%f,%f,%f,%f)\n",
                     fillStyle_.c_str(), c.r, c.g, c.b, c.a, r.x, r.y, r.w, r.h);
        debug_fill_rect_cnt++;
    }
    // 排查性修复：禁止非主线程直接进行 SDL 绘制，避免跨帧/跨线程导致闪烁
    if (g_main_thread_id_set && std::this_thread::get_id() != g_main_thread_id) {
        return;
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    SDL_RenderFillRectF(renderer, &r);
}

void MapCanvasImpl::strokeRect(float x, float y, float width, float height) {
    rect(x, y, width, height);
    stroke();
}

void MapCanvasImpl::clearRect(float x, float y, float width, float height) {
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    if (!renderer) {
        return;
    }
    // 不透明清除，避免窗口 alpha 被当成透明后在 macOS 合成成黑色
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    auto p0 = Apply(transform_, x, y);
    auto p1 = Apply(transform_, x + width, y + height);
    SDL_FRect r{static_cast<float>(std::min(p0.x, p1.x)), static_cast<float>(std::min(p0.y, p1.y)),
                static_cast<float>(std::abs(p1.x - p0.x)), static_cast<float>(std::abs(p1.y - p0.y))};
    SDL_RenderFillRectF(renderer, &r);
}

void MapCanvasImpl::beginPath() {
    g_path_subpaths[this].clear();
}
void MapCanvasImpl::closePath() {
    auto& subpaths = g_path_subpaths[this];
    if (!subpaths.empty()) {
        subpaths.back().closed = true;
    }
}

void MapCanvasImpl::fill() {
    WarnIfNotMainThread("fill");
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    auto& subpaths = g_path_subpaths[this];
    if (!renderer || subpaths.empty()) {
        return;
    }
    auto c = ParseColor(fillStyle_, globalAlpha_);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);

    // 调试：观察是否存在把全屏盖黑的填充
    static int debug_fill_cnt = 0;
    if (debug_fill_cnt < 5) {
        float minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
        size_t all_pts = 0;
        for (const auto& sub : subpaths) {
            for (const auto& p : sub.points) {
                auto tp = Apply(transform_, p.x, p.y);
                minx = std::min(minx, tp.x);
                miny = std::min(miny, tp.y);
                maxx = std::max(maxx, tp.x);
                maxy = std::max(maxy, tp.y);
                all_pts++;
            }
        }
        std::fprintf(stderr,
                     "[MapCanvasImpl][dbg] fill: style=%s globalAlpha=%f rgba=(%u,%u,%u,%u) pts=%zu "
                     "bbox=(%f,%f)-(%f,%f)\n",
                     fillStyle_.c_str(), globalAlpha_, c.r, c.g, c.b, c.a, all_pts, minx, miny, maxx,
                     maxy);
        debug_fill_cnt++;
    }
    for (const auto& sub : subpaths) {
        const auto& pts = sub.points;
        if (!sub.closed || pts.size() < 3) {
            continue;
        }
        std::vector<PointD> transformed;
        transformed.reserve(pts.size());
        for (const auto& p : pts) {
            transformed.push_back(Apply(transform_, p.x, p.y));
        }
        const bool is_suspect_orange = (fillStyle_ == "#fcdcaeff" || fillStyle_ == "#FCDCAEFF" ||
                                        fillStyle_ == "#fcdcae" || fillStyle_ == "#FCDCAE");
        if (is_suspect_orange) {
            static int s_fill_orange_dbg_count = 0;
            if (s_fill_orange_dbg_count < 40) {
                float minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
                for (const auto& tp : transformed) {
                    minx = std::min(minx, tp.x);
                    miny = std::min(miny, tp.y);
                    maxx = std::max(maxx, tp.x);
                    maxy = std::max(maxy, tp.y);
                }
                std::fprintf(stderr,
                             "[MapCanvasImpl][fill-poly][dbg] style=%s closed=%d pts=%zu bbox=(%f,%f)-(%f,%f)\n",
                             fillStyle_.c_str(), sub.closed ? 1 : 0, transformed.size(), minx, miny, maxx, maxy);
                s_fill_orange_dbg_count++;
            }
        }
        FillSimplePolygonScanline(renderer, transformed, c, is_suspect_orange, fillStyle_.c_str());
    }
}

void MapCanvasImpl::stroke() {
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    auto& subpaths = g_path_subpaths[this];
    if (!renderer || subpaths.empty() || lineWidth_ <= 0.0) {
        return;
    }
    auto c = ParseColor(strokeStyle_, globalAlpha_);
    const float radius = static_cast<float>(lineWidth_ * 0.5);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    const bool use_dash = !lineDash_.empty() && std::accumulate(lineDash_.begin(), lineDash_.end(), 0.0f) > 1e-9;
    static int debug_stroke_cnt = 0;
    if (debug_stroke_cnt < 8) {
        float minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
        size_t all_pts = 0;
        for (const auto& sub : subpaths) {
            for (const auto& p : sub.points) {
                auto tp = Apply(transform_, p.x, p.y);
                minx = std::min(minx, tp.x);
                miny = std::min(miny, tp.y);
                maxx = std::max(maxx, tp.x);
                maxy = std::max(maxy, tp.y);
                all_pts++;
            }
        }
        std::fprintf(stderr,
                     "[MapCanvasImpl][dbg] stroke: style=%s width=%f rgba=(%u,%u,%u,%u) pts=%zu "
                     "bbox=(%f,%f)-(%f,%f)\n",
                     strokeStyle_.c_str(), lineWidth_, c.r, c.g, c.b, c.a, all_pts, minx, miny,
                     maxx, maxy);
        debug_stroke_cnt++;
    }
    for (const auto& sub : subpaths) {
        const auto& pts = sub.points;
        if (pts.size() < 2) {
            continue;
        }
        if (!use_dash) {
            // 实线（或全零虚线样式退化为实线）：保持原有逻辑不变。
            // 使用圆盘补齐 join/cap，减少折线连接处视觉断裂。
            for (size_t i = 0; i < pts.size(); ++i) {
                auto center = Apply(transform_, pts[i].x, pts[i].y);
                StrokeRoundDisc(renderer, center, radius, c);
            }
            for (size_t i = 1; i < pts.size(); ++i) {
                auto p0 = Apply(transform_, pts[i - 1].x, pts[i - 1].y);
                auto p1 = Apply(transform_, pts[i].x, pts[i].y);
                StrokeSegmentQuad(renderer, p0, p1, static_cast<float>(lineWidth_), c);
            }
            if (sub.closed) {
                auto p0 = Apply(transform_, pts.back().x, pts.back().y);
                auto p1 = Apply(transform_, pts.front().x, pts.front().y);
                StrokeSegmentQuad(renderer, p0, p1, static_cast<float>(lineWidth_), c);
            }
        } else {
            // 虚线：dash 相位在同一 subpath 内的各 segment（含 closed 的闭合段）间连续累计，
            // 每个新 subpath 重新从 0 开始（对应 Canvas 规范：每个子路径独立重启虚线节奏）。
            // 按 lineCap/lineJoin 只在 dash 端点/dash 内部折点补圆盘，gap 内不补，与真实 Canvas 一致。
            const bool round_cap = (lineCap_ == "round");
            // 本实现没有真正的 miter/bevel join：虚线跨过折点时若不补圆盘，相邻两段的矩形之间
            // 会漏出背景（表现为虚线内部雪花点状空洞）。实线分支本身就是每个折点都补圆盘，
            // 这里对虚线保持一致，统一按 round join 处理，保证描边填充完整。
            const bool round_join = true;
            float dash_offset = 0.0;
            for (size_t i = 1; i < pts.size(); ++i) {
                auto p0 = Apply(transform_, pts[i - 1].x, pts[i - 1].y);
                auto p1 = Apply(transform_, pts[i].x, pts[i].y);
                StrokeDashedSegment(renderer, p0, p1, static_cast<float>(lineWidth_), c, lineDash_, dash_offset,
                                    round_cap, round_join);
            }
            if (sub.closed) {
                auto p0 = Apply(transform_, pts.back().x, pts.back().y);
                auto p1 = Apply(transform_, pts.front().x, pts.front().y);
                StrokeDashedSegment(renderer, p0, p1, static_cast<float>(lineWidth_), c, lineDash_, dash_offset,
                                    round_cap, round_join);
            }
        }
    }
}

void MapCanvasImpl::moveTo(float x, float y) {
    auto& subpaths = g_path_subpaths[this];
    subpaths.push_back(PathSubpath{});
    subpaths.back().points.push_back(PointD{x, y});
}
void MapCanvasImpl::lineTo(float x, float y) {
    auto& subpaths = g_path_subpaths[this];
    if (subpaths.empty()) {
        subpaths.push_back(PathSubpath{});
    }
    subpaths.back().points.push_back(PointD{x, y});
}
void MapCanvasImpl::quadraticCurveTo(float, float, float x, float y) { lineTo(x, y); }
void MapCanvasImpl::bezierCurveTo(float, float, float, float, float x, float y) { lineTo(x, y); }
void MapCanvasImpl::arcTo(float, float, float x2, float y2, float) { lineTo(x2, y2); }
void MapCanvasImpl::arc(float, float, float, float, float, bool) {}
void MapCanvasImpl::clip() {}
bool MapCanvasImpl::isPointInPath(float, float) { return false; }
void MapCanvasImpl::fillText(const std::string& text, float x, float y, float) {
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    if (!renderer || text.empty()) {
        return;
    }
    int font_px = ParseFontPx(font_, 12);
    TTF_Font* font = GetSimHeiFont(font_px);
    if (!font) {
        return;
    }
    auto c = ParseColor(fillStyle_, globalAlpha_);
    SDL_Color color{c.r, c.g, c.b, c.a};
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) {
        return;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) {
        SDL_FreeSurface(surf);
        return;
    }
    auto p = Apply(transform_, x, y);
    SDL_FPoint anchor = ComputeAlignedTextPos(p.x, p.y, surf->w, surf->h, textAlign_, textBaseline_);
    SDL_FRect dst{anchor.x, anchor.y, static_cast<float>(surf->w), static_cast<float>(surf->h)};
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    SDL_RenderCopyF(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

void MapCanvasImpl::strokeText(const std::string& text, float x, float y, float) {
    if (lineWidth_ <= 0.0) {
        return;
    }
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    if (!renderer || text.empty()) {
        return;
    }
    int font_px = ParseFontPx(font_, 12);
    TTF_Font* font = GetSimHeiFont(font_px);
    if (!font) {
        return;
    }
    auto c = ParseColor(strokeStyle_, globalAlpha_);
    SDL_Color color{c.r, c.g, c.b, c.a};
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) {
        return;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) {
        SDL_FreeSurface(surf);
        return;
    }
    auto p = Apply(transform_, x, y);
    SDL_FPoint anchor = ComputeAlignedTextPos(p.x, p.y, surf->w, surf->h, textAlign_, textBaseline_);
    int r = std::max(1, static_cast<int>(std::lround(lineWidth_ * 0.5)));
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    for (int oy = -r; oy <= r; ++oy) {
        for (int ox = -r; ox <= r; ++ox) {
            if (ox == 0 && oy == 0) {
                continue;
            }
            SDL_FRect dst{anchor.x + static_cast<float>(ox), anchor.y + static_cast<float>(oy),
                          static_cast<float>(surf->w), static_cast<float>(surf->h)};
            SDL_RenderCopyF(renderer, tex, nullptr, &dst);
        }
    }
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

bool MapCanvasImpl::measureText(const std::string& text, float& width, float& height) {
    int font_px = ParseFontPx(font_, 12);
    TTF_Font* font = GetSimHeiFont(font_px);
    if (!font) {
        width = static_cast<float>(text.size() * font_px);
        height = static_cast<float>(font_px);
        return false;
    }
    int w = 0;
    int h = 0;
    if (TTF_SizeUTF8(font, text.c_str(), &w, &h) != 0) {
        width = static_cast<float>(text.size() * font_px);
        height = static_cast<float>(font_px);
        return false;
    }
    width = static_cast<float>(w);
    height = static_cast<float>(h);
    return true;
}

void MapCanvasImpl::drawImage(const std::shared_ptr<void>& image, float dx, float dy) {
    drawImage(image, dx, dy, 32.0, 32.0);
}

void MapCanvasImpl::drawImage(const std::shared_ptr<void>& image, float dx, float dy, float dw, float dh) {
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    if (!renderer || !image) {
        return;
    }
    std::string* p = static_cast<std::string*>(image.get());
    if (!p) {
        return;
    }
    auto& cache = g_texture_cache[renderer];
    SDL_Texture* tex = nullptr;
    auto it = cache.find(*p);
    if (it != cache.end()) {
        tex = it->second;
    } else {
        SDL_Surface* s = IMG_Load(p->c_str());
        if (s) {
            tex = SDL_CreateTextureFromSurface(renderer, s);
            SDL_FreeSurface(s);
            if (tex) {
                cache[*p] = tex;
            }
        }
    }
    auto pos = Apply(transform_, dx, dy);
    SDL_FRect dst{static_cast<float>(pos.x), static_cast<float>(pos.y), static_cast<float>(dw), static_cast<float>(dh)};
    if (tex) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        float rotationAngle = std::atan2(transform_.b, transform_.a);
        float rotationDeg = rotationAngle * 180.0 / M_PI;
        SDL_FPoint origin_center{0.0f, 0.0f};
        SDL_RenderCopyExF(renderer, tex, nullptr, &dst, rotationDeg, &origin_center, SDL_FLIP_NONE);
    } else {
        // auto c = ParseColor("#666666", 0.8);
        // SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
        // SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        // SDL_RenderFillRectF(renderer, &dst);
    }
}

void MapCanvasImpl::drawImage(const std::shared_ptr<void>& image, float, float, float, float, float dx, float dy, float dw, float dh) {
    drawImage(image, dx, dy, dw, dh);
}

std::shared_ptr<void> MapCanvasImpl::createLinearGradient(float, float, float, float) { return nullptr; }
std::shared_ptr<void> MapCanvasImpl::createRadialGradient(float, float, float, float, float, float) { return nullptr; }
std::shared_ptr<void> MapCanvasImpl::createPattern(const std::shared_ptr<void>&, const std::string&) { return nullptr; }
std::shared_ptr<void> MapCanvasImpl::getImageData(float, float, float, float) { return nullptr; }
void MapCanvasImpl::putImageData(const std::shared_ptr<void>&, float, float) {}
void MapCanvasImpl::putImageData(const std::shared_ptr<void>&, float, float, float, float, float, float) {}
void MapCanvasImpl::setShadowOffsetX(float offsetX) { shadowOffsetX_ = offsetX; }
float MapCanvasImpl::getShadowOffsetX() const { return shadowOffsetX_; }
void MapCanvasImpl::setShadowOffsetY(float offsetY) { shadowOffsetY_ = offsetY; }
float MapCanvasImpl::getShadowOffsetY() const { return shadowOffsetY_; }
void MapCanvasImpl::setShadowBlur(float blur) { shadowBlur_ = blur; }
float MapCanvasImpl::getShadowBlur() const { return shadowBlur_; }
void MapCanvasImpl::setShadowColor(const std::string& color) { shadowColor_ = color; }
std::string MapCanvasImpl::getShadowColor() const { return shadowColor_; }
void MapCanvasImpl::setGlobalCompositeOperation(const std::string& operation) { globalCompositeOperation_ = operation; }
std::string MapCanvasImpl::getGlobalCompositeOperation() const { return globalCompositeOperation_; }
void MapCanvasImpl::setCanvas(void* canvas) {
    canvas_ = canvas;
    if (!g_main_thread_id_set) {
        g_main_thread_id = std::this_thread::get_id();
        g_main_thread_id_set = true;
    }
}

void MapCanvasImpl::setCanvasSize(int width, int height) {
    canvas_width_ = width;
    canvas_height_ = height;
}
bool MapCanvasImpl::isCanvasValid() const { return canvas_ != nullptr; }
void MapCanvasImpl::clear() {
    WarnIfNotMainThread("clear");
    auto* renderer = static_cast<SDL_Renderer*>(canvas_);
    if (!renderer) {
        return;
    }
    // 每帧清屏后恢复为默认状态，避免帧间状态污染
    transform_ = TransformArray{1.0, 0.0, 0.0, 1.0, 0.0, 0.0};
    globalAlpha_ = 1.0;
    g_path_subpaths[this].clear();
    // 排查性修复：禁止非主线程直接进行 SDL 清屏，避免跨帧/跨线程导致闪烁
    if (g_main_thread_id_set && std::this_thread::get_id() != g_main_thread_id) {
        return;
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    // 诊断期改为地图默认浅底色，避免被纯黑清屏掩盖实际绘制结果
    SDL_SetRenderDrawColor(renderer, 245, 243, 240, 255);
    static int debug_cnt = 0;
    if (debug_cnt < 5) {
        std::fprintf(stderr, "[MapCanvasImpl][dbg] clear renderer=%p\n", renderer);
        debug_cnt++;
    }
    // 若设置了 viewport，用 FillRect 只清当前视口，避免多实例互相覆盖整个 renderer
    SDL_Rect vp{};
    SDL_RenderGetViewport(renderer, &vp);
    if (vp.w > 0 && vp.h > 0) {
        SDL_FRect r{0.0f, 0.0f, static_cast<float>(vp.w), static_cast<float>(vp.h)};
        SDL_RenderFillRectF(renderer, &r);
    } else {
        SDL_RenderClear(renderer);
    }
}
} // namespace baidu::rtos_map::view
