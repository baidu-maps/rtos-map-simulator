#include "freertos_app.h"
#include "crash_handler.h"

#if defined(_WIN32) || defined(__APPLE__)
// SetSimulatorLogFile 定义在平台 adapter 实现中
extern "C" void SetSimulatorLogFile(FILE* f);
#endif

#include <SDL.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>
#ifdef _WIN32
#include <filesystem>
#include <cstdlib>
#include <windows.h>
#else
#include <signal.h>
#include <pthread.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#endif

#include "app_config.h"
#ifndef _WIN32
#include "command/map_command_server.h"
#endif
#include "demo/default_map_page.h"
#include "demo/draw_marker_page.h"
#include "demo/offline_download_page.h"
#include "demo/reverse_geocode_page.h"
#include "demo/route_tile_download_page.h"
#include "demo/walking_route_plan_page.h"
#include "demo/poi_search_page.h"
#include "demo/geocode_search_page.h"
#include "demo/route_search_page.h"
#include "demo/multi_map_page.h"
#include "demo/mecp_page.h"
#include "map_runtime.h"
#include "route_navi_demo.h"

namespace baidu::rtos_map::view::canvas_detail { void SetMainThreadIdFromMainThread(); }

#ifdef _WIN32
// 直接运行时（双击 / 从终端运行），将日志同步写入 exe 同目录的 mapapp_<时间戳>.log。
// 不替换 stdout/stderr 标准流（避免 Debug CRT _write 断言），而是通过
// SetSimulatorLogFile() 为日志函数挂载一个额外的输出文件。
// 通过 run_demo.ps1 管道运行时 stdout 为 FILE_TYPE_PIPE，此函数直接返回。
static void SetupDirectRunLogIfNeeded() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE && hOut != nullptr &&
        GetFileType(hOut) == FILE_TYPE_PIPE) {
        return;
    }

    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t* last = wcsrchr(exePath, L'\\');
    if (last) *(last + 1) = L'\0';

    SYSTEMTIME st = {};
    GetLocalTime(&st);

    wchar_t logPath[MAX_PATH] = {};
    swprintf(logPath, MAX_PATH,
             L"%smapapp_%04d%02d%02d_%02d%02d%02d.log",
             exePath,
             (int)st.wYear, (int)st.wMonth, (int)st.wDay,
             (int)st.wHour, (int)st.wMinute, (int)st.wSecond);

    FILE* f = _wfopen(logPath, L"w");
    if (f) {
        setvbuf(f, nullptr, _IONBF, 0);  // 无缓冲，确保崩溃前也能落盘
        SetSimulatorLogFile(f);
    }
}
#endif

#if defined(__APPLE__)
namespace {

std::string GetMacExecutablePath() {
    char path[PATH_MAX] = {0};
    uint32_t size = static_cast<uint32_t>(sizeof(path));
    if (_NSGetExecutablePath(path, &size) != 0) {
        return "";
    }
    char resolved[PATH_MAX] = {0};
    if (realpath(path, resolved) == nullptr) {
        return std::string(path);
    }
    return std::string(resolved);
}

// .app 启动时日志写到 mapapp_demo.app 同级目录；裸可执行文件则写到 exe 同级
std::string GetMacRuntimeLogBaseDir(const std::string& exePath) {
    const std::string marker = ".app/Contents/MacOS/";
    const size_t markerPos = exePath.find(marker);
    if (markerPos != std::string::npos) {
        // .../dist_macos/mapapp_demo.app/Contents/MacOS/mapapp_demo -> .../dist_macos
        const std::string bundlePath = exePath.substr(0, markerPos) + ".app";
        const size_t slash = bundlePath.find_last_of('/');
        if (slash == std::string::npos) {
            return ".";
        }
        return bundlePath.substr(0, slash);
    }
    const size_t slash = exePath.find_last_of('/');
    if (slash == std::string::npos) {
        return ".";
    }
    return exePath.substr(0, slash);
}

std::string GetMacExecutableDir(const std::string& exePath) {
    const size_t slash = exePath.find_last_of('/');
    if (slash == std::string::npos) {
        return ".";
    }
    return exePath.substr(0, slash);
}

bool PathExists(const std::string& path) {
    struct stat st {};
    return stat(path.c_str(), &st) == 0;
}

void SetupTlsCaBundleOnMac(const std::string& exePath) {
    const std::string exeDir = GetMacExecutableDir(exePath);
    const std::string caBundle = exeDir + "/certs/ca-bundle.crt";
    struct stat st {};
    if (stat(caBundle.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) {
        std::fprintf(stderr, "[mapapp_demo] CA bundle not found: %s\n", caBundle.c_str());
        return;
    }
    setenv("CURL_CA_BUNDLE", caBundle.c_str(), 1);
    setenv("SSL_CERT_FILE", caBundle.c_str(), 1);
    std::fprintf(stderr, "[mapapp_demo] TLS CA bundle: %s\n", caBundle.c_str());
}

void SetupMapAppScriptPathOnMac(const std::string& exePath) {
    const std::string exeDir = GetMacExecutableDir(exePath);
    SetMapAppScriptPath(exeDir + "/scripts/demo.js");
}

void LogRuntimePathProbe(const std::string& exePath) {
    const std::string exeDir = GetMacExecutableDir(exePath);
    const std::string bdMap = exeDir + "/app/bd_map";
    const std::string defaultTile = bdMap + "/com.baidu.BaiduMap/cache/DefaultTileLayer";
    const std::string theme = bdMap + "/com.baidu.BaiduMap/cache/CommonTheme.sty";

    std::fprintf(stderr, "[mapapp_demo] executable=%s\n", exePath.c_str());
    std::fprintf(stderr, "[mapapp_demo] exe_dir=%s\n", exeDir.c_str());
    std::fprintf(stderr, "[mapapp_demo] probe bd_map=%s exists=%d\n", bdMap.c_str(), PathExists(bdMap) ? 1 : 0);
    std::fprintf(stderr, "[mapapp_demo] probe DefaultTileLayer=%s exists=%d\n",
                 defaultTile.c_str(), PathExists(defaultTile) ? 1 : 0);
    std::fprintf(stderr, "[mapapp_demo] probe CommonTheme.sty=%s exists=%d\n",
                 theme.c_str(), PathExists(theme) ? 1 : 0);
    std::fflush(stderr);
}

void SetupRuntimeLogOnMac() {
    const std::string exePath = GetMacExecutablePath();
    if (exePath.empty()) {
        return;
    }

    const std::string logDir = GetMacRuntimeLogBaseDir(exePath);
    std::time_t now = std::time(nullptr);
    std::tm localTm {};
    localtime_r(&now, &localTm);
    char ts[32] = {0};
    std::strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", &localTm);

    const std::string logPath = logDir + "/mapapp_" + std::string(ts) + ".log";
    FILE* f = std::fopen(logPath.c_str(), "w");
    std::string effectiveLogPath = logPath;
    if (f == nullptr) {
        effectiveLogPath = std::string("/tmp/mapapp_") + std::string(ts) + ".log";
        f = std::fopen(effectiveLogPath.c_str(), "w");
    }
    if (f == nullptr) {
        return;
    }
    std::setvbuf(f, nullptr, _IONBF, 0);
    SetSimulatorLogFile(f);
    std::fprintf(stderr, "[mapapp_demo] runtime log file: %s\n", effectiveLogPath.c_str());
    SetupTlsCaBundleOnMac(exePath);
    LogRuntimePathProbe(exePath);
    std::fflush(stderr);
}

}  // namespace
#endif

namespace {
struct DemoItem {
    int id;
    std::string name;
};

struct UiState {
    int selected_index{0};
    int scroll_index{0};
    std::string status_text{"等待地图初始化完成"};
};

bool UpdateStatusText(UiState& ui, const std::string& text) {
    if (ui.status_text == text) {
        return false;
    }
    ui.status_text = text;
    return true;
}

bool IsShortcutModifierPressed(Uint16 mod) {
    return (mod & KMOD_GUI) != 0 || (mod & KMOD_CTRL) != 0;
}

std::string Utf8PopBack(const std::string& s) {
    if (s.empty()) {
        return s;
    }
    size_t pos = s.size();
    do {
        --pos;
    } while (pos > 0 && (static_cast<unsigned char>(s[pos]) & 0xC0) == 0x80);
    return s.substr(0, pos);
}

std::string GetClipboardTextString() {
    if (!SDL_HasClipboardText()) {
        return "";
    }
    char* clip = SDL_GetClipboardText();
    if (!clip) {
        return "";
    }
    std::string text(clip);
    SDL_free(clip);
    return text;
}

bool CopyTextToClipboard(const std::string& text) {
    return SDL_SetClipboardText(text.c_str()) == 0;
}

bool AppendClipboardText(std::string& target) {
    const std::string clip = GetClipboardTextString();
    if (clip.empty()) {
        return false;
    }
    target += clip;
    return true;
}

constexpr int kBottomPanelHeight = 260;
constexpr int kListVisibleCount = 4;
constexpr int kRowHeight = 52;

// Demo 面板固定宽度
constexpr int kPanelWidth = 466;
constexpr int kSearchPanelWidth = 466;

// 从共享配置获取表盘尺寸
const int kMapWidth = simulator::GetMapWidth();
const int kMapHeight = simulator::GetMapHeight();
const int kWindowWidth = kMapWidth + kPanelWidth;
const int kWindowHeight = kMapHeight + kBottomPanelHeight;
const int kPanelX = kMapWidth;
const int kSearchPanelX = kMapWidth + kPanelWidth;  // 第三列起始 x

// 窗口显示缩放：默认原始大小，或"适配屏幕"等比放大。
// 采用 SDL 逻辑分辨率（保真放大/放大镜）：SDK 仍按表盘原生分辨率渲染，
// 仅由 SDL renderer 在显示层等比缩放整幅逻辑画面，鼠标坐标由 SDL 自动换算回逻辑坐标系。
enum class ViewScaleMode { Default, FitScreen };
ViewScaleMode g_view_scale_mode = ViewScaleMode::Default;

const std::vector<std::string> kFontCandidates = {
#ifdef _WIN32
    "C:/Windows/Fonts/msyh.ttc",
    "C:/Windows/Fonts/msyhbd.ttc",
    "C:/Windows/Fonts/simsun.ttc",
    "C:/Windows/Fonts/simhei.ttf",
    "C:/Windows/Fonts/simfang.ttf",
    "C:/Windows/Fonts/arial.ttf",
#else
    "/System/Library/Fonts/PingFang.ttc",
    "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
    "/Library/Fonts/Arial Unicode.ttf",
#endif
};

TTF_Font* LoadUIFont(int size) {
    for (const auto& path : kFontCandidates) {
        TTF_Font* font = TTF_OpenFont(path.c_str(), size);
        if (font) {
            return font;
        }
    }
    return nullptr;
}

void FillPolygon(SDL_Renderer* renderer, const std::vector<SDL_FPoint>& pts, SDL_Color color) {
    if (!renderer || pts.size() < 3) {
        return;
    }
    std::vector<SDL_Vertex> vtx(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        vtx[i].position = pts[i];
        vtx[i].color = color;
        vtx[i].tex_coord = SDL_FPoint{0.0f, 0.0f};
    }
    std::vector<int> indices;
    indices.reserve((pts.size() - 2) * 3);
    for (size_t i = 1; i + 1 < pts.size(); ++i) {
        indices.push_back(0);
        indices.push_back(static_cast<int>(i));
        indices.push_back(static_cast<int>(i + 1));
    }
    SDL_RenderGeometry(renderer, nullptr, vtx.data(), static_cast<int>(vtx.size()),
                       indices.data(), static_cast<int>(indices.size()));
}

void DrawWatchViewportMask(SDL_Renderer* renderer, const simulator::WatchStyle& style) {
    const float w = static_cast<float>(style.width);
    const float h = static_cast<float>(style.height);
    SDL_Color mask{0, 0, 0, 255};

    if (style.shape == simulator::WatchShape::CIRCLE) {
        // 圆形表盘：绘制四个角的扇形遮罩
        constexpr int kSegmentsPerQuarter = 64;
        const float cx = w * 0.5f;
        const float cy = h * 0.5f;
        const float r = std::min(w, h) * 0.5f;

        auto make_corner_poly = [&](float corner_x, float corner_y, float start_deg, float end_deg) {
            std::vector<SDL_FPoint> poly;
            poly.reserve(kSegmentsPerQuarter + 3);
            poly.push_back(SDL_FPoint{corner_x, corner_y});
            for (int i = 0; i <= kSegmentsPerQuarter; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(kSegmentsPerQuarter);
                float deg = start_deg + (end_deg - start_deg) * t;
                float rad = deg * static_cast<float>(M_PI) / 180.0f;
                poly.push_back(SDL_FPoint{cx + r * std::cos(rad), cy + r * std::sin(rad)});
            }
            FillPolygon(renderer, poly, mask);
        };

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        make_corner_poly(0.0f, 0.0f, 180.0f, 270.0f); // 左上角：从 180 度到 270 度
        make_corner_poly(w, 0.0f, 270.0f, 360.0f);    // 右上角：从 270 度到 360 度
        make_corner_poly(w, h, 0.0f, 90.0f);          // 右下角：从 0 度到 90 度
        make_corner_poly(0.0f, h, 90.0f, 180.0f);     // 左下角：从 90 度到 180 度
    } else {
        // 方形表盘：绘制四个角的小圆角遮罩
        constexpr int kSegmentsPerCorner = 32;
        const float corner_radius = 120.0f;  // 圆角半径 120px

        auto make_rounded_corner_mask = [&](float corner_x, float corner_y, float cx_corner, float cy_corner,
                                                 float start_deg, float end_deg) {
            std::vector<SDL_FPoint> poly;
            poly.reserve(kSegmentsPerCorner + 3);
            poly.push_back(SDL_FPoint{corner_x, corner_y});
            for (int i = 0; i <= kSegmentsPerCorner; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(kSegmentsPerCorner);
                float deg = start_deg + (end_deg - start_deg) * t;
                float rad = deg * static_cast<float>(M_PI) / 180.0f;
                poly.push_back(SDL_FPoint{cx_corner + corner_radius * std::cos(rad),
                                            cy_corner + corner_radius * std::sin(rad)});
            }
            FillPolygon(renderer, poly, mask);
        };

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        make_rounded_corner_mask(0.0f, 0.0f, corner_radius, corner_radius, 180.0f, 270.0f);
        make_rounded_corner_mask(w, 0.0f, w - corner_radius, corner_radius, 270.0f, 360.0f);
        make_rounded_corner_mask(w, h, w - corner_radius, h - corner_radius, 0.0f, 90.0f);
        make_rounded_corner_mask(0.0f, h, corner_radius, h - corner_radius, 90.0f, 180.0f);
    }
}

void DrawText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color) {
    if (!renderer || !font || text.empty()) {
        return;
    }
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) {
        return;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) {
        SDL_FreeSurface(surf);
        return;
    }
    SDL_Rect dst{x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

void DrawSidePanel(SDL_Renderer* renderer, TTF_Font* title_font, TTF_Font* item_font,
                   const std::vector<DemoItem>& demos, const UiState& ui) {
    SDL_Rect panel_rect{kPanelX, 0, kPanelWidth, kMapHeight};
    SDL_SetRenderDrawColor(renderer, 245, 247, 250, 255);
    SDL_RenderFillRect(renderer, &panel_rect);

    DrawText(renderer, title_font, "Demo Select", kPanelX + 18, 14, SDL_Color{40, 40, 40, 255});

    SDL_Rect list_rect{kPanelX + 18, 48, kPanelWidth - 36, kRowHeight * kListVisibleCount};
    SDL_SetRenderDrawColor(renderer, 230, 233, 238, 255);
    SDL_RenderFillRect(renderer, &list_rect);

    int max_scroll = std::max(0, static_cast<int>(demos.size()) - kListVisibleCount);
    int scroll_index = std::clamp(ui.scroll_index, 0, max_scroll);
    int end_index = std::min(static_cast<int>(demos.size()), scroll_index + kListVisibleCount);
    for (int i = scroll_index; i < end_index; ++i) {
        int row = i - scroll_index;
        int row_top = list_rect.y + row * kRowHeight;
        SDL_Rect row_rect{list_rect.x + 2, row_top + 2, list_rect.w - 20, kRowHeight - 4};
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &row_rect);

        SDL_Rect radio_rect{row_rect.x + 10, row_top + (kRowHeight - 18) / 2, 18, 18};
        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        SDL_RenderDrawRect(renderer, &radio_rect);
        if (i == ui.selected_index) {
            SDL_Rect fill_rect{radio_rect.x + 4, radio_rect.y + 4, 10, 10};
            SDL_RenderFillRect(renderer, &fill_rect);
        }
        DrawText(renderer, item_font, demos[i].name, row_rect.x + 36, row_top + 16, SDL_Color{30, 30, 30, 255});
    }

    if (static_cast<int>(demos.size()) > kListVisibleCount) {
        SDL_Rect track{list_rect.x + list_rect.w - 10, list_rect.y + 4, 6, list_rect.h - 8};
        SDL_SetRenderDrawColor(renderer, 210, 214, 220, 255);
        SDL_RenderFillRect(renderer, &track);

        float ratio = static_cast<float>(kListVisibleCount) / static_cast<float>(demos.size());
        int thumb_h = std::max(24, static_cast<int>(track.h * ratio));
        float t = (max_scroll > 0) ? (static_cast<float>(scroll_index) / static_cast<float>(max_scroll)) : 0.0f;
        int thumb_y = track.y + static_cast<int>((track.h - thumb_h) * t);
        SDL_Rect thumb{track.x, thumb_y, track.w, thumb_h};
        SDL_SetRenderDrawColor(renderer, 130, 140, 155, 255);
        SDL_RenderFillRect(renderer, &thumb);
    }

    SDL_Rect button_rect{kPanelX + 18, list_rect.y + list_rect.h + 24, 120, 40};
    SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
    SDL_RenderFillRect(renderer, &button_rect);
    DrawText(renderer, item_font, "Confirm", button_rect.x + 24, button_rect.y + 11, SDL_Color{255, 255, 255, 255});

    // 缩放切换按钮：默认大小 <-> 适配屏幕（保真等比放大）
    SDL_Rect zoom_button_rect{button_rect.x + button_rect.w + 12, button_rect.y, 150, 40};
    SDL_SetRenderDrawColor(renderer, 90, 96, 110, 255);
    SDL_RenderFillRect(renderer, &zoom_button_rect);
    const char* zoom_label =
        (g_view_scale_mode == ViewScaleMode::FitScreen) ? "还原默认" : "适配屏幕";
    DrawText(renderer, item_font, zoom_label, zoom_button_rect.x + 26, zoom_button_rect.y + 11,
             SDL_Color{255, 255, 255, 255});

    DrawText(renderer, item_font, ui.status_text, kPanelX + 18, button_rect.y + button_rect.h + 14, SDL_Color{40, 40, 40, 255});
}

// RouteSearch 路线导航演示按钮：和 WalkingRouteNavi 的按钮同一行
SDL_Rect RouteNaviStartRect() { return SDL_Rect{18, kMapHeight + 92, 80, 34}; }
SDL_Rect RouteNaviPauseRect() { return SDL_Rect{104, kMapHeight + 92, 90, 34}; }
SDL_Rect RouteNaviViewRect() { return SDL_Rect{200, kMapHeight + 92, 140, 34}; }
SDL_Rect RouteNaviCruiseRect() { return SDL_Rect{18, kMapHeight + 132, 186, 34}; }

void DrawRouteNaviButton(SDL_Renderer* renderer, TTF_Font* font, const SDL_Rect& rect, const std::string& label,
                         SDL_Color color, bool enabled) {
    if (enabled) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 170, 174, 180, 255);
    }
    SDL_RenderFillRect(renderer, &rect);
    DrawText(renderer, font, label, rect.x + 10, rect.y + 8, SDL_Color{255, 255, 255, 255});
}

void DrawRouteNaviDemoButtons(SDL_Renderer* renderer, TTF_Font* font) {
    const RouteNaviDemoState state = GetRouteNaviDemoState();
    if (state.phase == RouteNaviPhase::IDLE) {
        return;
    }
    const bool running = state.phase == RouteNaviPhase::RUNNING;
    DrawRouteNaviButton(renderer, font, RouteNaviStartRect(), "Start", SDL_Color{38, 112, 255, 255},
                        state.phase == RouteNaviPhase::READY);
    DrawRouteNaviButton(renderer, font, RouteNaviPauseRect(), state.paused ? "Resume" : "Pause",
                        state.paused ? SDL_Color{60, 140, 60, 255} : SDL_Color{200, 100, 40, 255}, running);
    DrawRouteNaviButton(renderer, font, RouteNaviViewRect(), std::string("视图: ") + state.viewMode,
                        SDL_Color{90, 90, 160, 255},
                        running || state.phase == RouteNaviPhase::FINISHED || state.phase == RouteNaviPhase::CRUISE);
    if (state.cruiseSupported) {
        const bool cruiseOn = state.phase == RouteNaviPhase::CRUISE;
        DrawRouteNaviButton(renderer, font, RouteNaviCruiseRect(), std::string("巡航: ") + state.cruiseState,
                            cruiseOn ? SDL_Color{38, 112, 255, 255} : SDL_Color{120, 120, 120, 255}, true);
    }
}

bool InRouteNaviRect(int x, int y, const SDL_Rect& r) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

// 处理 RouteSearch 路线导航演示按钮点击；点中按钮返回 true 并给出状态栏文字
bool HandleRouteNaviDemoClick(int x, int y, std::string* status) {
    const RouteNaviDemoState state = GetRouteNaviDemoState();
    if (state.phase == RouteNaviPhase::IDLE) {
        return false;
    }
    if (InRouteNaviRect(x, y, RouteNaviStartRect())) {
        StartRouteNaviDemo();
        *status = GetRouteNaviDemoState().phase == RouteNaviPhase::RUNNING ? "导航已开始" : "导航已开始过，请重新规划";
        return true;
    }
    if (InRouteNaviRect(x, y, RouteNaviPauseRect())) {
        ToggleRouteNaviDemoPause();
        *status = GetRouteNaviDemoState().paused ? "导航已暂停" : "导航已继续";
        return true;
    }
    if (InRouteNaviRect(x, y, RouteNaviViewRect())) {
        CycleRouteNaviDemoViewMode();
        *status = std::string("视图模式: ") + GetRouteNaviDemoState().viewMode;
        return true;
    }
    if (state.cruiseSupported && InRouteNaviRect(x, y, RouteNaviCruiseRect())) {
        bool was_cruising = GetRouteNaviDemoState().phase == RouteNaviPhase::CRUISE;
        ToggleRouteCruiseDemo();
        if (GetRouteNaviDemoState().phase == RouteNaviPhase::CRUISE) {
            *status = "巡航已开始";
        } else if (was_cruising) {
            *status = "巡航已停止，请重新规划路线";
        } else {
            *status = "巡航启动失败（见日志 [Cruise] start=0），请重新规划路线";
        }
        return true;
    }
    return false;
}

void DrawBottomPanel(SDL_Renderer* renderer, TTF_Font* title_font, TTF_Font* item_font,
                     float zoom_level, double rotation_angle, const std::string& coord_text, bool coord_focused,
                     const std::string& zoom_input_text, bool zoom_focused,
                     const std::string& rotate_input_text, bool rotate_focused,
                     int map_style_selected, const std::string& style_path_text, bool style_path_focused,
                     int mouse_x, int mouse_y,
                     const std::string& navi_interval_input_text, bool navi_interval_focused,
                     bool show_scale_control) {
    SDL_Rect panel_rect{0, kMapHeight, kWindowWidth + kSearchPanelWidth, kBottomPanelHeight};
    SDL_SetRenderDrawColor(renderer, 235, 238, 242, 255);
    SDL_RenderFillRect(renderer, &panel_rect);

    SDL_SetRenderDrawColor(renderer, 200, 204, 210, 255);
    SDL_RenderDrawLine(renderer, 0, kMapHeight, kWindowWidth + kSearchPanelWidth, kMapHeight);

    int half_w = kWindowWidth / 2;

    DrawText(renderer, title_font, "地图信息", 18, kMapHeight + 12, SDL_Color{40, 40, 40, 255});

    char level_buf[32];
    std::snprintf(level_buf, sizeof(level_buf), "level: %.3f", zoom_level);
    DrawText(renderer, item_font, level_buf, 18, kMapHeight + 42, SDL_Color{30, 30, 30, 255});

    char rotate_buf[32];
    std::snprintf(rotate_buf, sizeof(rotate_buf), "rotate: %.1f", rotation_angle);
    DrawText(renderer, item_font, rotate_buf, 18, kMapHeight + 62, SDL_Color{30, 30, 30, 255});

    if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI)) {
        SDL_Rect pause_rect{18, kMapHeight + 92, 110, 34};
        SDL_Rect start_rect{136, kMapHeight + 92, 110, 34};
        const bool paused = IsWalkingRouteNaviPaused();
        if (paused) {
            SDL_SetRenderDrawColor(renderer, 60, 140, 60, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 200, 100, 40, 255);
        }
        SDL_RenderFillRect(renderer, &pause_rect);
        DrawText(renderer, item_font, paused ? "Resume" : "Pause", pause_rect.x + 24, pause_rect.y + 8,
                 SDL_Color{255, 255, 255, 255});

        SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
        SDL_RenderFillRect(renderer, &start_rect);
        DrawText(renderer, item_font, "Start", start_rect.x + 28, start_rect.y + 8,
                 SDL_Color{255, 255, 255, 255});

        SDL_Rect track_rect{254, kMapHeight + 92, 130, 34};
        SDL_SetRenderDrawColor(renderer, 60, 160, 80, 255);
        SDL_RenderFillRect(renderer, &track_rect);
        DrawText(renderer, item_font, "Start+录轨迹", track_rect.x + 8, track_rect.y + 8,
                 SDL_Color{255, 255, 255, 255});

        DrawText(renderer, item_font, "点间距(m)", 18, kMapHeight + 132, SDL_Color{30, 30, 30, 255});
        SDL_Rect navi_interval_input_rect{96, kMapHeight + 128, 72, 28};
        SDL_SetRenderDrawColor(renderer, navi_interval_focused ? 200 : 255,
                               navi_interval_focused ? 220 : 255,
                               navi_interval_focused ? 255 : 255, 255);
        SDL_RenderFillRect(renderer, &navi_interval_input_rect);
        SDL_SetRenderDrawColor(renderer, navi_interval_focused ? 60 : 180,
                               navi_interval_focused ? 120 : 184,
                               navi_interval_focused ? 220 : 190, 255);
        SDL_RenderDrawRect(renderer, &navi_interval_input_rect);
        const std::string navi_interval_display = navi_interval_input_text.empty() ? "6" : navi_interval_input_text;
        DrawText(renderer, item_font, navi_interval_display, navi_interval_input_rect.x + 6,
                 navi_interval_input_rect.y + 6, SDL_Color{20, 20, 20, 255});
    } // navi 暂停按钮

    if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH)) {
        DrawRouteNaviDemoButtons(renderer, item_font);
    }

    SDL_SetRenderDrawColor(renderer, 200, 204, 210, 255);
    SDL_RenderDrawLine(renderer, half_w, kMapHeight + 4, half_w, kWindowHeight - 4);

    DrawText(renderer, title_font, "地图操作区", half_w + 18, kMapHeight + 12, SDL_Color{40, 40, 40, 255});

    // 纬度,经度输入框
    SDL_Rect coord_input_rect{half_w + 18, kMapHeight + 42, 220, 28};
    SDL_SetRenderDrawColor(renderer, coord_focused ? 200 : 255, coord_focused ? 220 : 255, coord_focused ? 255 : 255, 255);
    SDL_RenderFillRect(renderer, &coord_input_rect);
    SDL_SetRenderDrawColor(renderer, coord_focused ? 60 : 180, coord_focused ? 120 : 184, coord_focused ? 220 : 190, 255);
    SDL_RenderDrawRect(renderer, &coord_input_rect);
    const std::string display_text = coord_text.empty() ? "lat,lng" : coord_text;
    SDL_Color text_color = coord_text.empty() ? SDL_Color{160, 160, 160, 255} : SDL_Color{20, 20, 20, 255};
    DrawText(renderer, item_font, display_text, coord_input_rect.x + 6, coord_input_rect.y + 6, text_color);

    // 设置中心点按钮
    SDL_Rect set_center_rect{coord_input_rect.x + coord_input_rect.w + 6, kMapHeight + 42, 60, 28};
    SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
    SDL_RenderFillRect(renderer, &set_center_rect);
    DrawText(renderer, item_font, "设置", set_center_rect.x + 10, set_center_rect.y + 6, SDL_Color{255, 255, 255, 255});

    // 缩放级别输入框
    SDL_Rect zoom_input_rect{half_w + 18, kMapHeight + 80, 100, 28};
    SDL_SetRenderDrawColor(renderer, zoom_focused ? 200 : 255, zoom_focused ? 220 : 255, zoom_focused ? 255 : 255, 255);
    SDL_RenderFillRect(renderer, &zoom_input_rect);
    SDL_SetRenderDrawColor(renderer, zoom_focused ? 60 : 180, zoom_focused ? 120 : 184, zoom_focused ? 220 : 190, 255);
    SDL_RenderDrawRect(renderer, &zoom_input_rect);
    const std::string zoom_display = zoom_input_text.empty() ? "zoom" : zoom_input_text;
    SDL_Color zoom_text_color = zoom_input_text.empty() ? SDL_Color{160, 160, 160, 255} : SDL_Color{20, 20, 20, 255};
    DrawText(renderer, item_font, zoom_display, zoom_input_rect.x + 6, zoom_input_rect.y + 6, zoom_text_color);

    // 设置缩放按钮
    SDL_Rect set_zoom_rect{zoom_input_rect.x + zoom_input_rect.w + 6, zoom_input_rect.y, 60, 28};
    SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
    SDL_RenderFillRect(renderer, &set_zoom_rect);
    DrawText(renderer, item_font, "设置", set_zoom_rect.x + 10, set_zoom_rect.y + 6, SDL_Color{255, 255, 255, 255});

    // 快速缩放按钮
    SDL_Rect zoomin_rect{set_zoom_rect.x + set_zoom_rect.w + 10, zoom_input_rect.y, 55, 28};
    SDL_SetRenderDrawColor(renderer, 60, 140, 60, 255);
    SDL_RenderFillRect(renderer, &zoomin_rect);
    DrawText(renderer, item_font, "Z+1", zoomin_rect.x + 12, zoomin_rect.y + 6, SDL_Color{255, 255, 255, 255});

    SDL_Rect zoomout_rect{zoomin_rect.x + zoomin_rect.w + 10, zoomin_rect.y, 55, 28};
    SDL_SetRenderDrawColor(renderer, 180, 60, 60, 255);
    SDL_RenderFillRect(renderer, &zoomout_rect);
    DrawText(renderer, item_font, "Z-1", zoomout_rect.x + 12, zoomout_rect.y + 6, SDL_Color{255, 255, 255, 255});

    // 旋转角输入框
    SDL_Rect rotate_input_rect{half_w + 18, kMapHeight + 118, 100, 28};
    SDL_SetRenderDrawColor(renderer, rotate_focused ? 200 : 255, rotate_focused ? 220 : 255, rotate_focused ? 255 : 255, 255);
    SDL_RenderFillRect(renderer, &rotate_input_rect);
    SDL_SetRenderDrawColor(renderer, rotate_focused ? 60 : 180, rotate_focused ? 120 : 184, rotate_focused ? 220 : 190, 255);
    SDL_RenderDrawRect(renderer, &rotate_input_rect);
    const std::string rotate_display = rotate_input_text.empty() ? "angle" : rotate_input_text;
    SDL_Color rotate_text_color = rotate_input_text.empty() ? SDL_Color{160, 160, 160, 255} : SDL_Color{20, 20, 20, 255};
    DrawText(renderer, item_font, rotate_display, rotate_input_rect.x + 6, rotate_input_rect.y + 6, rotate_text_color);

    SDL_Rect set_rotate_rect{rotate_input_rect.x + rotate_input_rect.w + 6, rotate_input_rect.y, 60, 28};
    SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
    SDL_RenderFillRect(renderer, &set_rotate_rect);
    DrawText(renderer, item_font, "设置", set_rotate_rect.x + 10, set_rotate_rect.y + 6, SDL_Color{255, 255, 255, 255});

    // 旋转按钮
    SDL_Rect rotate_plus_rect{set_rotate_rect.x + set_rotate_rect.w + 10, rotate_input_rect.y, 65, 28};
    SDL_SetRenderDrawColor(renderer, 100, 60, 180, 255);
    SDL_RenderFillRect(renderer, &rotate_plus_rect);
    DrawText(renderer, item_font, "R+90", rotate_plus_rect.x + 10, rotate_plus_rect.y + 6, SDL_Color{255, 255, 255, 255});

    SDL_Rect rotate_minus_rect{rotate_plus_rect.x + rotate_plus_rect.w + 10, rotate_plus_rect.y, 65, 28};
    SDL_SetRenderDrawColor(renderer, 140, 60, 140, 255);
    SDL_RenderFillRect(renderer, &rotate_minus_rect);
    DrawText(renderer, item_font, "R-90", rotate_minus_rect.x + 10, rotate_minus_rect.y + 6, SDL_Color{255, 255, 255, 255});

    SDL_Rect rotate_plus30_rect{rotate_minus_rect.x + rotate_minus_rect.w + 10, rotate_minus_rect.y, 55, 28};
    SDL_SetRenderDrawColor(renderer, 80, 120, 180, 255);
    SDL_RenderFillRect(renderer, &rotate_plus30_rect);
    DrawText(renderer, item_font, "+30", rotate_plus30_rect.x + 10, rotate_plus30_rect.y + 6, SDL_Color{255, 255, 255, 255});

    SDL_Rect rotate_minus30_rect{rotate_plus30_rect.x + rotate_plus30_rect.w + 10, rotate_plus30_rect.y, 55, 28};
    SDL_SetRenderDrawColor(renderer, 160, 80, 120, 255);
    SDL_RenderFillRect(renderer, &rotate_minus30_rect);
    DrawText(renderer, item_font, "-30", rotate_minus30_rect.x + 10, rotate_minus30_rect.y + 6, SDL_Color{255, 255, 255, 255});

    // 主题切换
    int half_w2 = kWindowWidth / 2;
    DrawText(renderer, item_font, "内置主题:", half_w2 + 18, kMapHeight + 156, SDL_Color{40, 40, 40, 255});

    const SDL_Color style_active{38, 112, 255, 255};
    const SDL_Color style_inactive{210, 214, 220, 255};

    SDL_Rect style_light_rect{half_w2 + 120, kMapHeight + 152, 60, 28};
    SDL_SetRenderDrawColor(renderer,
        map_style_selected == 0 ? style_active.r : style_inactive.r,
        map_style_selected == 0 ? style_active.g : style_inactive.g,
        map_style_selected == 0 ? style_active.b : style_inactive.b, 255);
    SDL_RenderFillRect(renderer, &style_light_rect);
    DrawText(renderer, item_font, "浅色", style_light_rect.x + 10, style_light_rect.y + 6,
             SDL_Color{255, 255, 255, 255});

    SDL_Rect style_dark_rect{style_light_rect.x + style_light_rect.w + 8, kMapHeight + 152, 60, 28};
    SDL_SetRenderDrawColor(renderer,
        map_style_selected == 1 ? style_active.r : style_inactive.r,
        map_style_selected == 1 ? style_active.g : style_inactive.g,
        map_style_selected == 1 ? style_active.b : style_inactive.b, 255);
    SDL_RenderFillRect(renderer, &style_dark_rect);
    DrawText(renderer, item_font, "深色", style_dark_rect.x + 10, style_dark_rect.y + 6,
             SDL_Color{255, 255, 255, 255});

    SDL_Rect style_apply_rect{style_dark_rect.x + style_dark_rect.w + 12, kMapHeight + 152, 90, 28};
    SDL_SetRenderDrawColor(renderer, 52, 120, 246, 255);
    SDL_RenderFillRect(renderer, &style_apply_rect);
    DrawText(renderer, item_font, "切换样式", style_apply_rect.x + 10, style_apply_rect.y + 6,
             SDL_Color{255, 255, 255, 255});

    // 样式文件路径
    DrawText(renderer, item_font, "样式文件:", half_w2 + 18, kMapHeight + 192, SDL_Color{40, 40, 40, 255});

    SDL_Rect style_path_input_rect{half_w2 + 120, kMapHeight + 188, 160, 28};
    SDL_SetRenderDrawColor(renderer, style_path_focused ? 200 : 255, style_path_focused ? 220 : 255, style_path_focused ? 255 : 255, 255);
    SDL_RenderFillRect(renderer, &style_path_input_rect);
    SDL_SetRenderDrawColor(renderer, style_path_focused ? 60 : 180, style_path_focused ? 120 : 184, style_path_focused ? 220 : 190, 255);
    SDL_RenderDrawRect(renderer, &style_path_input_rect);
    std::string style_path_display;
    SDL_Color style_path_color;
    if (style_path_text.empty()) {
        style_path_display = "选择.sty文件";
        style_path_color = SDL_Color{160, 160, 160, 255};
    } else {
        style_path_display = style_path_text;
        int tw = 0, th = 0;
        TTF_SizeUTF8(item_font, style_path_display.c_str(), &tw, &th);
        int max_w = style_path_input_rect.w - 12;
        if (tw > max_w) {
            while (style_path_display.size() > 4) {
                style_path_display.erase(0, 1);
                std::string trial = "..." + style_path_display;
                TTF_SizeUTF8(item_font, trial.c_str(), &tw, &th);
                if (tw <= max_w) {
                    style_path_display = trial;
                    break;
                }
            }
            if (tw > max_w) style_path_display = "..." + style_path_display;
        }
        style_path_color = SDL_Color{20, 20, 20, 255};
    }
    DrawText(renderer, item_font, style_path_display, style_path_input_rect.x + 6, style_path_input_rect.y + 6, style_path_color);

    // tooltip: hover 输入框时显示完整路径（自动换行，点击可复制）
    if (!style_path_text.empty() &&
        mouse_x >= style_path_input_rect.x && mouse_x <= style_path_input_rect.x + style_path_input_rect.w &&
        mouse_y >= style_path_input_rect.y && mouse_y <= style_path_input_rect.y + style_path_input_rect.h) {
        const int max_tip_w = 300;
        int line_h = 0;
        TTF_SizeUTF8(item_font, "A", nullptr, &line_h);
        std::vector<std::string> tip_lines;
        std::string remaining = style_path_text;
        while (!remaining.empty()) {
            int tw = 0;
            TTF_SizeUTF8(item_font, remaining.c_str(), &tw, nullptr);
            if (tw <= max_tip_w) {
                tip_lines.push_back(remaining);
                break;
            }
            size_t cut = remaining.size();
            while (cut > 1) {
                cut--;
                TTF_SizeUTF8(item_font, remaining.substr(0, cut).c_str(), &tw, nullptr);
                if (tw <= max_tip_w) break;
            }
            tip_lines.push_back(remaining.substr(0, cut));
            remaining = remaining.substr(cut);
        }
        int tip_total_h = static_cast<int>(tip_lines.size()) * (line_h + 2);
        int tip_x = style_path_input_rect.x;
        int tip_y = style_path_input_rect.y - tip_total_h - 8;
        int tip_max_w = 0;
        for (auto& ln : tip_lines) {
            int lw = 0;
            TTF_SizeUTF8(item_font, ln.c_str(), &lw, nullptr);
            if (lw > tip_max_w) tip_max_w = lw;
        }
        SDL_Rect tip_bg{tip_x - 4, tip_y - 4, tip_max_w + 8, tip_total_h + 8};
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 240);
        SDL_RenderFillRect(renderer, &tip_bg);
        int cur_y = tip_y;
        for (auto& ln : tip_lines) {
            DrawText(renderer, item_font, ln, tip_x, cur_y, SDL_Color{255, 255, 255, 255});
            cur_y += line_h + 2;
        }
        DrawText(renderer, item_font, "(click to copy)", tip_x, cur_y, SDL_Color{180, 180, 180, 255});
    }

    SDL_Rect style_path_browse_rect{style_path_input_rect.x + style_path_input_rect.w + 8, kMapHeight + 188, 60, 28};
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderFillRect(renderer, &style_path_browse_rect);
    DrawText(renderer, item_font, "浏览", style_path_browse_rect.x + 10, style_path_browse_rect.y + 6, SDL_Color{255, 255, 255, 255});

    SDL_Rect style_path_apply_rect{style_path_browse_rect.x + style_path_browse_rect.w + 8, kMapHeight + 188, 60, 28};
    SDL_SetRenderDrawColor(renderer, 52, 120, 246, 255);
    SDL_RenderFillRect(renderer, &style_path_apply_rect);
    DrawText(renderer, item_font, "应用", style_path_apply_rect.x + 10, style_path_apply_rect.y + 6, SDL_Color{255, 255, 255, 255});

    // 比例尺勾选框
    SDL_Rect scale_control_checkbox_rect{half_w + 120, kMapHeight + 224, 20, 20};
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderFillRect(renderer, &scale_control_checkbox_rect);
    SDL_SetRenderDrawColor(renderer, 140, 144, 150, 255);
    SDL_RenderDrawRect(renderer, &scale_control_checkbox_rect);
    if (show_scale_control) {
        SDL_Rect checkbox_fill{scale_control_checkbox_rect.x + 4, scale_control_checkbox_rect.y + 4, 12, 12};
        SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
        SDL_RenderFillRect(renderer, &checkbox_fill);
    }
    DrawText(renderer, item_font, "显示比例尺", scale_control_checkbox_rect.x + scale_control_checkbox_rect.w + 8,
             scale_control_checkbox_rect.y + 1, SDL_Color{40, 40, 40, 255});
}

bool ApplyNaviSimPointIntervalFromText(const std::string& text) {
    double interval = 0.0;
    if (std::sscanf(text.c_str(), "%lf", &interval) != 1 || interval <= 0.0) {
        return false;
    }
    SetNaviSimPointIntervalM(interval);
    return true;
}

bool IsConsoleLeftPanelDemo() {
    const int active_demo_id = GetActiveDemoId();
    return active_demo_id == static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD) ||
           active_demo_id == static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD) ||
           active_demo_id == static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE) ||
           active_demo_id == static_cast<int>(MapRuntime::DemoId::MECP_DEMO);
}

bool IsRightSearchPanelDemo() {
    const int active_demo_id = GetActiveDemoId();
    return active_demo_id == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH) ||
           active_demo_id == static_cast<int>(MapRuntime::DemoId::POI_SEARCH) ||
           active_demo_id == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH);
}

bool IsBottomPanelDemo() {
    const int active_demo_id = GetActiveDemoId();
    return active_demo_id == static_cast<int>(MapRuntime::DemoId::DEFAULT_MAP) ||
           active_demo_id == static_cast<int>(MapRuntime::DemoId::DRAW_MARKER) ||
           IsRightSearchPanelDemo() ||
           active_demo_id == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI);
}

int GetCurrentLayoutWidth() {
    int width = kWindowWidth;
    if (IsRightSearchPanelDemo()) {
        width += kSearchPanelWidth;
    }
    return width;
}

int GetCurrentLayoutHeight() {
    return IsBottomPanelDemo() ? kWindowHeight : kMapHeight;
}

// 加宽后尽量把窗口放在当前显示器可用区域内，避免第三列直接出屏。
void ClampAndCenterWindow(SDL_Window* window) {
    if (!window) {
        return;
    }
    int display_index = SDL_GetWindowDisplayIndex(window);
    if (display_index < 0) {
        display_index = 0;
    }
    SDL_Rect usable{};
    if (SDL_GetDisplayUsableBounds(display_index, &usable) != 0) {
        return;
    }

    int win_w = 0;
    int win_h = 0;
    SDL_GetWindowSize(window, &win_w, &win_h);

    int x = usable.x + std::max(0, (usable.w - win_w) / 2);
    int y = usable.y + std::max(0, (usable.h - win_h) / 2);
    if (win_w > usable.w) {
        x = usable.x;
    }
    if (win_h > usable.h) {
        y = usable.y;
    }
    SDL_SetWindowPosition(window, x, y);
}

void RequestFullFrameRepaint(bool& ui_dirty, bool& ui_waiting_render) {
    ui_dirty = true;
    ui_waiting_render = PostMapRenderEvent();
}

// 计算当前缩放倍数：Default=1.0；FitScreen=在当前显示器可用区域内等比放到最大。
double ComputeViewScale(SDL_Window* window, int logical_w, int logical_h) {
    if (g_view_scale_mode == ViewScaleMode::Default || logical_w <= 0 || logical_h <= 0) {
        return 1.0;
    }
    int display_index = window ? SDL_GetWindowDisplayIndex(window) : 0;
    if (display_index < 0) {
        display_index = 0;
    }
    SDL_Rect usable{};
    if (SDL_GetDisplayUsableBounds(display_index, &usable) != 0 || usable.w <= 0 || usable.h <= 0) {
        return 1.0;
    }
    double scale_w = static_cast<double>(usable.w) / static_cast<double>(logical_w);
    double scale_h = static_cast<double>(usable.h) / static_cast<double>(logical_h);
    double scale = std::min(scale_w, scale_h);
    scale *= 0.98;  // 留一点边距，避免顶满屏幕边缘
    if (scale < 1.0) {
        scale = 1.0;
    }
    return scale;
}

// 固定逻辑分辨率为当前布局尺寸，再按缩放倍数设定真实窗口大小；SDL 自动等比缩放并换算鼠标坐标。
void ApplyViewScale(SDL_Window* window, SDL_Renderer* renderer) {
    if (!window || !renderer) {
        return;
    }
    const int logical_w = GetCurrentLayoutWidth();
    const int logical_h = GetCurrentLayoutHeight();
    SDL_RenderSetLogicalSize(renderer, logical_w, logical_h);
    const double scale = ComputeViewScale(window, logical_w, logical_h);
    const int win_w = static_cast<int>(std::lround(logical_w * scale));
    const int win_h = static_cast<int>(std::lround(logical_h * scale));
    SDL_SetWindowSize(window, win_w, win_h);
    ClampAndCenterWindow(window);
}

// 高 DPI / resize 后 drawable 可能比逻辑布局大，用底色填满未绘制边距，避免拖窗露出黑边。
void FillRendererMargins(SDL_Renderer* renderer, int content_width, int content_height) {
    if (!renderer) {
        return;
    }
    int out_w = 0;
    int out_h = 0;
    if (SDL_GetRendererOutputSize(renderer, &out_w, &out_h) != 0) {
        return;
    }
    // 若设置了逻辑分辨率（缩放显示），绘制坐标处于逻辑空间，边距判断也须用逻辑尺寸，
    // 否则会拿真实像素尺寸和逻辑内容尺寸比较，画出无效矩形。
    int logical_w = 0;
    int logical_h = 0;
    SDL_RenderGetLogicalSize(renderer, &logical_w, &logical_h);
    if (logical_w > 0 && logical_h > 0) {
        out_w = logical_w;
        out_h = logical_h;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 245, 247, 250, 255);
    if (out_w > content_width) {
        SDL_Rect right_margin{content_width, 0, out_w - content_width, out_h};
        SDL_RenderFillRect(renderer, &right_margin);
    }
    if (out_h > content_height) {
        SDL_Rect bottom_margin{0, content_height, out_w, out_h - content_height};
        SDL_RenderFillRect(renderer, &bottom_margin);
    }
}

bool PointInRect(int x, int y, const SDL_Rect& rect) {
    return x >= rect.x && x < (rect.x + rect.w) && y >= rect.y && y < (rect.y + rect.h);
}

OfflineRuntimeSnapshot BuildOfflineFilteredSnapshot(const OfflineRuntimeSnapshot& source,
                                                    const std::string& exact_city_name,
                                                    OfflineCityListMode list_mode) {
    OfflineRuntimeSnapshot filtered;
    filtered.status_text = source.status_text;

    for (const auto& city : source.cities) {
        if (list_mode == OfflineCityListMode::DOWNLOADED) {
            // OfflineRuntime 的 downloadable 列表里，can_download=false 对应“已下载/Completed”
            if (city.can_download) {
                continue;
            }
        }

        if (exact_city_name.empty() || city.city_name == exact_city_name) {
            filtered.cities.push_back(city);
        }
    }
    return filtered;
}

/**
 * 统计触摸设备上的实际有效的物理手指数量。
 * 
 * @return 物理手指数量，排除无效手指
 */
int CountPhysicalFingers(SDL_TouchID touchId) {
    int count = 0;
    int total = SDL_GetNumTouchFingers(touchId);
    for (int i = 0; i < total; i++) {
        SDL_Finger* finger = SDL_GetTouchFinger(touchId, i);
        if (finger != nullptr && finger->id != 0) {
            count++;
        }
    }
    return count;
}
} // namespace

#if defined(_WIN32) && defined(__MINGW32__)
extern int main(int argc, char** argv);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) { return main(0, nullptr); }
#endif

#ifdef _WIN32
namespace {
#if defined(__MINGW32__)
void SetupRuntimeLogFileOnWindows() {
    char modulePath[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return;
    }

    std::filesystem::path exePath(modulePath);
    std::filesystem::path exeDir = exePath.parent_path();
    std::filesystem::path logsDir = exeDir / "logs";
    std::error_code ec;
    std::filesystem::create_directories(logsDir, ec);
    if (ec) {
        return;
    }

    std::time_t now = std::time(nullptr);
    std::tm localTm{};
    localtime_s(&localTm, &now);
    char ts[32] = {0};
    std::strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", &localTm);

    std::filesystem::path logFile = logsDir / ("run_" + std::string(ts) + "_runtime.log");
    FILE* fp = std::freopen(logFile.string().c_str(), "a", stdout);
    if (fp == nullptr) {
        return;
    }
    std::freopen(logFile.string().c_str(), "a", stderr);
    std::printf("[mapapp_demo] runtime log file: %s\n", logFile.string().c_str());
    std::fflush(stdout);
}
#endif

#if defined(__MINGW32__)
void SetupTlsCaBundleOnWindows() {
    char modulePath[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return;
    }
    std::filesystem::path exePath(modulePath);
    std::filesystem::path exeDir = exePath.parent_path();
    std::filesystem::path caBundle = exeDir / "certs" / "ca-bundle.crt";
    std::error_code ec;
    if (!std::filesystem::exists(caBundle, ec) || ec) {
        return;
    }

    std::string caBundleStr = caBundle.string();
    _putenv_s("CURL_CA_BUNDLE", caBundleStr.c_str());
    _putenv_s("SSL_CERT_FILE", caBundleStr.c_str());
}
#endif

void WriteRuntimeBootstrapLogOnWindows() {
    char modulePath[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return;
    }
    std::filesystem::path exePath(modulePath);
    std::filesystem::path exeDir = exePath.parent_path();
    std::filesystem::path logsDir = exeDir / "logs";
    std::error_code ec;
    std::filesystem::create_directories(logsDir, ec);
    if (ec) {
        return;
    }
    std::time_t now = std::time(nullptr);
    std::tm localTm{};
    localtime_s(&localTm, &now);
    char ts[32] = {0};
    std::strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", &localTm);
    std::filesystem::path markerFile = logsDir / ("run_" + std::string(ts) + "_bootstrap.log");
    FILE* marker = std::fopen(markerFile.string().c_str(), "a");
    if (marker != nullptr) {
        std::fprintf(marker, "[mapapp_demo] bootstrap, exe=%s\n", modulePath);
        std::fclose(marker);
    }
}
}  // namespace
#endif

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

#ifdef _WIN32
#if defined(__MINGW32__)
    SetupTlsCaBundleOnWindows();
#endif
    WriteRuntimeBootstrapLogOnWindows();
#if defined(__MINGW32__)
    SetupRuntimeLogFileOnWindows();
#else
    SetupDirectRunLogIfNeeded();
#endif
    {
        wchar_t exePath[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        wchar_t* lastSlash = wcsrchr(exePath, L'\\');
        if (lastSlash) {
            *(lastSlash + 1) = L'\0';
        }
        int len = WideCharToMultiByte(CP_UTF8, 0, exePath, -1, nullptr, 0, nullptr, nullptr);
        std::string exeDir(len, '\0');
        WideCharToMultiByte(CP_UTF8, 0, exePath, -1, exeDir.data(), len, nullptr, nullptr);
        if (!exeDir.empty() && exeDir.back() == '\0') {
            exeDir.pop_back();
        }
        SetMapAppScriptPath(exeDir + "scripts\\demo.js");
    }
#else
    {
        sigset_t tickSet;
        sigemptyset(&tickSet);
        sigaddset(&tickSet, SIGALRM);
        pthread_sigmask(SIG_BLOCK, &tickSet, nullptr);
    }
#if defined(__APPLE__)
    {
        const std::string exePath = GetMacExecutablePath();
        if (!exePath.empty()) {
            SetupMapAppScriptPathOnMac(exePath);
        }
    }
    SetupRuntimeLogOnMac();
#endif
#endif

    InitCrashHandler();

    // 告诉 SDL 将触摸板数据作为原生的多点触控（Touch）设备处理，而不是普通的鼠标
    // 允许从触摸板接收原始的 Touch/Finger 事件
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear"); // 修复旋转导致的缩放图片时的纹理过滤质量
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        return 1;
    }
    if (TTF_Init() != 0) {
        SDL_Quit();
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("FreeRTOS MapAPP", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          kWindowWidth, kWindowHeight, SDL_WINDOW_SHOWN);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return 1;
    }
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }
    TTF_Font* title_font = LoadUIFont(19);
    TTF_Font* item_font = LoadUIFont(16);
    if (!title_font || !item_font) {
        std::fprintf(stderr, "LoadUIFont failed: %s\n", TTF_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    MarkMapMainThread();

    // 明确告知 SDL 主线程，避免 MapCanvasImpl 误判导致 future.wait 死锁
    baidu::rtos_map::view::canvas_detail::SetMainThreadIdFromMainThread();

    SetMapCanvasContext(renderer);
    // 建立逻辑分辨率坐标系（默认 1x）：使窗口缩放时鼠标坐标由 SDL 自动换算，命中测试无需改动。
    ApplyViewScale(window, renderer);
    StartMapAppSchedulerAsync();
#ifndef _WIN32
    StartMapCommandServer();
#endif

    const std::vector<DemoItem> demos = {
        {static_cast<int>(MapRuntime::DemoId::DEFAULT_MAP), "默认地图"},
        {static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI), "步行导航路书"},
        {static_cast<int>(MapRuntime::DemoId::DRAW_MARKER), "绘制标注点"},
        {static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD), "离线地图下载"},
        {static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD), "路线瓦片下载"},
        {static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH), "路线检索"},
        {static_cast<int>(MapRuntime::DemoId::POI_SEARCH), "POI检索"},
        {static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH), "地名地理编码搜索"},
        {static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE), "逆地理编码"},
        {static_cast<int>(MapRuntime::DemoId::MULTI_MAP), "多实例地图"},
        {static_cast<int>(MapRuntime::DemoId::MECP_DEMO), "智能场景识别"},
    };
    UiState ui;
    int offline_scroll_index = 0;
    OfflineRuntimeSnapshot offline_snapshot;
    OfflineRuntimeSnapshot offline_filtered_snapshot;
    OfflineDownloadPageUiState offline_page_ui_state;
    std::string offline_search_applied_text;
    bool offline_search_input_active = false;
    RouteTileDownloadUiState route_tile_ui_state;
    RouteTileRuntimeSnapshot route_tile_snapshot;
    ReverseGeocodeUiState reverse_geocode_ui_state;
    ReverseGeocodeRuntimeSnapshot reverse_geocode_snapshot;
    bool reverse_geocode_text_input_active = false;
    MecpPageUiState mecp_ui_state;
    MecpRuntimeSnapshot mecp_snapshot;
    bool mecp_text_input_active = false;
    bool route_text_input_active = false;
    bool coord_text_input_active = false;
    std::string coord_input_text;
    bool zoom_text_input_active = false;
    std::string zoom_input_text;
    bool rotate_text_input_active = false;
    std::string rotate_input_text;
    int map_style_selected = 0;
    bool show_scale_control = false;
    bool style_path_input_active = false;
    std::string style_path_text;
    bool navi_interval_text_input_active = false;
    std::string navi_interval_input_text = "6";
    RouteSearchPageUiState route_search_ui_state;
    RouteSearchRuntimeSnapshot route_search_snapshot;
    PoiSearchPageUiState poi_search_ui_state;
    PoiSearchRuntimeSnapshot poi_search_snapshot;
    GeocodeSearchPageUiState geocode_search_ui_state;
    GeoCodeSearchRuntimeSnapshot geocode_search_snapshot;
    bool ui_dirty = true;
    bool ui_waiting_render = false;
    bool default_demo_bootstrapped = false;
    bool running = true;
    bool mouse_left_down = false;
    bool rotation_active = false;
    float last_rotation_angle = 0.0f;
    bool last_rotation_clockwise = false;
    int mouse_x = 0;
    int mouse_y = 0;
    SDL_Rect list_rect{kPanelX + 18, 48, kPanelWidth - 36, kRowHeight * kListVisibleCount};
    SDL_Rect button_rect{kPanelX + 18, list_rect.y + list_rect.h + 24, 120, 40};
    SDL_Rect zoom_button_rect{button_rect.x + button_rect.w + 12, button_rect.y, 150, 40};
    SDL_Rect coord_input_rect{kWindowWidth / 2 + 18, kMapHeight + 42, 220, 28};
    SDL_Rect set_center_rect{coord_input_rect.x + coord_input_rect.w + 6, kMapHeight + 42, 60, 28};
    SDL_Rect zoom_input_rect{kWindowWidth / 2 + 18, kMapHeight + 80, 100, 28};
    SDL_Rect set_zoom_rect{zoom_input_rect.x + zoom_input_rect.w + 6, kMapHeight + 80, 60, 28};
    SDL_Rect zoomin_rect{set_zoom_rect.x + set_zoom_rect.w + 10, kMapHeight + 80, 55, 28};
    SDL_Rect zoomout_rect{zoomin_rect.x + zoomin_rect.w + 10, kMapHeight + 80, 55, 28};
    SDL_Rect rotate_input_rect{kWindowWidth / 2 + 18, kMapHeight + 118, 100, 28};
    SDL_Rect set_rotate_rect{rotate_input_rect.x + rotate_input_rect.w + 6, rotate_input_rect.y, 60, 28};
    SDL_Rect rotate_plus_rect{set_rotate_rect.x + set_rotate_rect.w + 10, rotate_input_rect.y, 65, 28};
    SDL_Rect rotate_minus_rect{rotate_plus_rect.x + rotate_plus_rect.w + 10, rotate_plus_rect.y, 65, 28};
    SDL_Rect rotate_plus30_rect{rotate_minus_rect.x + rotate_minus_rect.w + 10, rotate_minus_rect.y, 55, 28};
    SDL_Rect rotate_minus30_rect{rotate_plus30_rect.x + rotate_plus30_rect.w + 10, rotate_plus30_rect.y, 55, 28};
    int half_w_style = kWindowWidth / 2;
    SDL_Rect style_light_rect{half_w_style + 120, kMapHeight + 152, 60, 28};
    SDL_Rect style_dark_rect{style_light_rect.x + style_light_rect.w + 8, kMapHeight + 152, 60, 28};
    SDL_Rect style_apply_rect{style_dark_rect.x + style_dark_rect.w + 12, kMapHeight + 152, 90, 28};
    SDL_Rect style_path_input_rect{half_w_style + 120, kMapHeight + 188, 160, 28};
    SDL_Rect style_path_browse_rect{style_path_input_rect.x + style_path_input_rect.w + 8, kMapHeight + 188, 60, 28};
    SDL_Rect style_path_apply_rect{style_path_browse_rect.x + style_path_browse_rect.w + 8, kMapHeight + 188, 60, 28};
    SDL_Rect scale_control_checkbox_rect{half_w_style + 120, kMapHeight + 224, 20, 20};
    SDL_Rect navi_pause_rect{18, kMapHeight + 92, 110, 34};
    SDL_Rect navi_start_rect{136, kMapHeight + 92, 110, 34};
    SDL_Rect navi_track_rect{254, kMapHeight + 92, 130, 34};
    SDL_Rect navi_interval_input_rect{96, kMapHeight + 128, 72, 28};
    std::string route_navi_status;
    while (running) {
        SDL_Event event;
        bool has_rendered_frame = false;
        while (SDL_PollEvent(&event)) {
#ifndef _WIN32
            bool command_should_quit = false;
            if (HandleMapCommandEvent(event, command_should_quit, renderer)) {
                if (command_should_quit) {
                    running = false;
                }
                ui_dirty = true;
                continue;
            }
#endif
            int realFingerCount = 0;
            if (event.type == SDL_FINGERDOWN || event.type == SDL_FINGERUP || 
                event.type == SDL_FINGERMOTION || event.type == SDL_MULTIGESTURE) {
                realFingerCount = CountPhysicalFingers(event.tfinger.touchId);
            }
            SDL_GetMouseState(&mouse_x, &mouse_y);
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_WINDOWEVENT) {
                const Uint8 window_event = event.window.event;
                if (window_event == SDL_WINDOWEVENT_EXPOSED ||
                    window_event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                    window_event == SDL_WINDOWEVENT_RESIZED
#ifdef _WIN32
                    || window_event == SDL_WINDOWEVENT_MOVED
#endif
                ) {
                    RequestFullFrameRepaint(ui_dirty, ui_waiting_render);
                }
            } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
                       event.button.x < kMapWidth && event.button.y < kMapHeight &&
                       !IsConsoleLeftPanelDemo()) {
                mouse_left_down = true;
                if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MULTI_MAP)) {
                    (void)MultiMapTouchDown(static_cast<float>(event.button.x), static_cast<float>(event.button.y));
                } else {
                    (void)OnMapTouchDown(static_cast<float>(event.button.x), static_cast<float>(event.button.y));
                }
            } else if (event.type == SDL_MOUSEMOTION && mouse_left_down) {
                if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MULTI_MAP)) {
                    (void)MultiMapTouchMove(static_cast<float>(event.motion.x), static_cast<float>(event.motion.y));
                } else {
                    (void)OnMapTouchMove(static_cast<float>(event.motion.x), static_cast<float>(event.motion.y));
                }
            } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
                mouse_left_down = false;
                if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MULTI_MAP)) {
                    (void)MultiMapTouchUp(static_cast<float>(event.button.x), static_cast<float>(event.button.y));
                } else if (!IsConsoleLeftPanelDemo()) {
                    // clamp x to map area to handle “press in map, release outside” without hanging gesture state
                    (void)OnMapTouchUp(static_cast<float>(std::clamp(event.button.x, 0, kMapWidth - 1)),
                                       static_cast<float>(event.button.y));
                }
                mouse_left_down = false;
                if (event.button.x < kMapWidth &&
                    GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD)) {
                    const auto action = HandleOfflineDownloadClick(event.button.x, event.button.y,
                                                                   kMapWidth, kMapHeight,
                                                                   offline_filtered_snapshot, offline_scroll_index,
                                                                   offline_page_ui_state);
                    if (action.type == OfflineDownloadAction::Type::REFRESH) {
                        RefreshOfflineDownloadData();
                        offline_snapshot = GetOfflineDownloadSnapshot();
                        offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                            offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                        offline_scroll_index = 0;
                        if (UpdateStatusText(ui, "离线数据已刷新")) ui_dirty = true;
                    } else if (action.type == OfflineDownloadAction::Type::DOWNLOAD) {
                        const bool ok = StartOfflineDownloadByCityName(action.city_name.c_str());
                        offline_snapshot = GetOfflineDownloadSnapshot();
                        offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                            offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                        if (UpdateStatusText(ui, ok ? ("开始下载: " + action.city_name) : ("下载失败: " + action.city_name))) {
                            ui_dirty = true;
                        }
                    } else if (action.type == OfflineDownloadAction::Type::DELETE_CITY_PACKAGE) {
                        const bool ok = DeleteOfflineCityPackageByCityName(action.city_name.c_str());
                        offline_snapshot = GetOfflineDownloadSnapshot();
                        offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                            offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                        if (UpdateStatusText(ui, ok ? ("已删除: " + action.city_name) : ("删除失败: " + action.city_name))) {
                            ui_dirty = true;
                        }
                    } else if (action.type == OfflineDownloadAction::Type::FOCUS_SEARCH_INPUT) {
                        offline_search_input_active = true;
                        offline_page_ui_state.search_input_focused = true;
                        SDL_StartTextInput();
                        ui_dirty = true;
                    } else if (action.type == OfflineDownloadAction::Type::CONFIRM_SEARCH) {
                        offline_search_applied_text = offline_page_ui_state.search_input_text;
                        offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                            offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                        offline_page_ui_state.show_no_match_tip =
                            (!offline_search_applied_text.empty() && offline_filtered_snapshot.cities.empty());
                        offline_scroll_index = 0;
                        offline_search_input_active = false;
                        offline_page_ui_state.search_input_focused = false;
                        SDL_StopTextInput();
                        if (offline_page_ui_state.show_no_match_tip) {
                            if (UpdateStatusText(ui, "没有对应的离线包")) ui_dirty = true;
                        } else {
                            if (UpdateStatusText(ui, offline_search_applied_text.empty()
                                                        ? "显示全部离线包"
                                                        : ("匹配离线包: " + offline_search_applied_text))) {
                                ui_dirty = true;
                            }
                        }
                    } else if (action.type == OfflineDownloadAction::Type::SWITCH_TO_DOWNLOADED_LIST) {
                        // 切换列表时保持已确认的搜索条件
                        if (offline_search_input_active) {
                            offline_search_input_active = false;
                            offline_page_ui_state.search_input_focused = false;
                            SDL_StopTextInput();
                        }
                        offline_page_ui_state.city_list_mode = OfflineCityListMode::DOWNLOADED;
                        offline_scroll_index = 0;
                        offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                            offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                        offline_page_ui_state.show_no_match_tip =
                            (!offline_search_applied_text.empty() && offline_filtered_snapshot.cities.empty());
                        if (UpdateStatusText(ui, "已切换到已下载列表")) ui_dirty = true;
                    } else if (action.type == OfflineDownloadAction::Type::SWITCH_TO_ALL_LIST) {
                        // 切换列表时保持已确认的搜索条件
                        if (offline_search_input_active) {
                            offline_search_input_active = false;
                            offline_page_ui_state.search_input_focused = false;
                            SDL_StopTextInput();
                        }
                        offline_page_ui_state.city_list_mode = OfflineCityListMode::ALL;
                        offline_scroll_index = 0;
                        offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                            offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                        offline_page_ui_state.show_no_match_tip =
                            (!offline_search_applied_text.empty() && offline_filtered_snapshot.cities.empty());
                        if (UpdateStatusText(ui, "已切换到全部列表")) ui_dirty = true;
                    }
                }

                if (event.button.x < kMapWidth &&
                    GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE)) {
                    const auto action = HandleReverseGeocodeClick(event.button.x, event.button.y,
                                                                  kMapWidth, kMapHeight,
                                                                  reverse_geocode_snapshot, reverse_geocode_ui_state);
                    if (action.type == ReverseGeocodeAction::Type::FOCUS_LAT ||
                        action.type == ReverseGeocodeAction::Type::FOCUS_LON) {
                        reverse_geocode_text_input_active = true;
                        SDL_StartTextInput();
                        ui_dirty = true;
                    } else if (action.type == ReverseGeocodeAction::Type::CONFIRM) {
                        reverse_geocode_text_input_active = false;
                        SDL_StopTextInput();
                        double lat = 0.0;
                        double lon = 0.0;
                        if (std::sscanf(reverse_geocode_ui_state.lat_text.c_str(), "%lf", &lat) != 1 ||
                            std::sscanf(reverse_geocode_ui_state.lon_text.c_str(), "%lf", &lon) != 1) {
                            if (UpdateStatusText(ui, "格式错误: 请输入有效经纬度")) {
                                ui_dirty = true;
                            }
                        } else {
                            RequestReverseGeocodeSearch(lat, lon);
                            reverse_geocode_snapshot = GetReverseGeocodeSnapshot();
                            if (UpdateStatusText(ui, "已发起逆地理编码请求")) {
                                ui_dirty = true;
                            }
                        }
                    } else {
                        reverse_geocode_text_input_active = false;
                        SDL_StopTextInput();
                        ui_dirty = true;
                    }
                }

                if (event.button.x < kMapWidth &&
                    GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MECP_DEMO)) {
                    const auto action = HandleMecpClick(event.button.x, event.button.y,
                                                        kMapWidth, kMapHeight,
                                                        mecp_snapshot, mecp_ui_state);
                    if (action.type == MecpAction::Type::FOCUS_INPUT) {
                        mecp_ui_state.focused_field = action.focus_field;
                        mecp_text_input_active = true;
                        SDL_StartTextInput();
                        ui_dirty = true;
                    } else if (action.type == MecpAction::Type::INIT) {
                        MecpInit();
                        mecp_snapshot = GetMecpSnapshot();
                        if (UpdateStatusText(ui, "mecp init")) ui_dirty = true;
                    } else if (action.type == MecpAction::Type::UNINIT) {
                        MecpUninit();
                        mecp_snapshot = GetMecpSnapshot();
                        if (UpdateStatusText(ui, "mecp uninit")) ui_dirty = true;
                    } else if (action.type == MecpAction::Type::UPDATE_CONFIG) {
                        if (action.toggle_only) {
                            mecp_ui_state.encrypt_enable = !mecp_ui_state.encrypt_enable;
                        } else {
                            MecpUpdateConfig(mecp_ui_state.encrypt_enable, mecp_ui_state.key_text);
                            mecp_snapshot = GetMecpSnapshot();
                        }
                        ui_dirty = true;
                    } else if (action.type == MecpAction::Type::REQUEST_DATA) {
                        double lat = 0.0, lng = 0.0;
                        std::sscanf(mecp_ui_state.lat_text.c_str(), "%lf", &lat);
                        std::sscanf(mecp_ui_state.lng_text.c_str(), "%lf", &lng);
                        int dl_radius = 0;
                        std::sscanf(mecp_ui_state.download_radius_text.c_str(), "%d", &dl_radius);
                        if (dl_radius != 0) {
                            MecpUpdateRequestRadius(dl_radius);
                        }
                        MecpRequestData(lat, lng, mecp_ui_state.coord_type,
                                        mecp_ui_state.place_type);
                        mecp_snapshot = GetMecpSnapshot();
                        if (UpdateStatusText(ui, "mecp request_data submitted")) ui_dirty = true;
                    } else if (action.type == MecpAction::Type::QUERY_DATA) {
                        MecpQueryData();
                        mecp_snapshot = GetMecpSnapshot();
                        if (UpdateStatusText(ui, "mecp query")) ui_dirty = true;
                    } else if (action.type == MecpAction::Type::DELETE_SELECTED) {
                        MecpDeleteSelected();
                        mecp_snapshot = GetMecpSnapshot();
                        if (UpdateStatusText(ui, "mecp delete submitted")) ui_dirty = true;
                    } else if (action.type == MecpAction::Type::RECOGNIZE) {
                        double rlat = 0.0, rlng = 0.0, rr = 0.0, rpr = 0.0;
                        std::sscanf(mecp_ui_state.rec_lat_text.c_str(), "%lf", &rlat);
                        std::sscanf(mecp_ui_state.rec_lng_text.c_str(), "%lf", &rlng);
                        std::sscanf(mecp_ui_state.rec_radius_text.c_str(), "%lf", &rr);
                        std::sscanf(mecp_ui_state.rec_poi_radius_text.c_str(), "%lf", &rpr);
                        MecpRecognize(rlat, rlng, mecp_ui_state.rec_coord_type,
                                      mecp_ui_state.rec_place_type,
                                      static_cast<int>(rr), static_cast<int>(rpr));
                        mecp_snapshot = GetMecpSnapshot();
                        if (UpdateStatusText(ui, "mecp recognize done")) ui_dirty = true;
                    } else if (action.type == MecpAction::Type::SELECT_DATASET) {
                        MecpSelectDataset(action.select_index);
                        mecp_snapshot = GetMecpSnapshot();
                        ui_dirty = true;
                    } else if (action.type == MecpAction::Type::CYCLE_DOWNLOAD_COORD_TYPE) {
                        mecp_ui_state.coord_type = (mecp_ui_state.coord_type + 1) % 3;
                        mecp_ui_state.rec_coord_type = mecp_ui_state.coord_type;
                        ui_dirty = true;
                    } else {
                        if (mecp_text_input_active) {
                            mecp_text_input_active = false;
                            mecp_ui_state.focused_field = MecpInputField::NONE;
                            SDL_StopTextInput();
                            ui_dirty = true;
                        }
                    }
                }

                if (event.button.x < kMapWidth &&
                    GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD)) {
                    const auto action = HandleRouteTileDownloadClick(event.button.x, event.button.y,
                                                                     kMapWidth, kMapHeight,
                                                                     route_tile_snapshot, route_tile_ui_state);
                    if (action.type == RouteTileDownloadAction::Type::FOCUS_PATH) {
                        route_text_input_active = true;
                        SDL_StartTextInput();
                    } else {
                        route_text_input_active = false;
                        SDL_StopTextInput();
                    }
                    if (action.type == RouteTileDownloadAction::Type::DOWNLOAD) {
                        SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                        const bool ok = StartRouteTileDownload();
                        route_tile_snapshot = GetRouteTileDownloadSnapshot();
                        if (UpdateStatusText(ui, ok ? "路线瓦片开始下载" : "路线瓦片下载失败")) {
                            ui_dirty = true;
                        }
                    } else if (action.type == RouteTileDownloadAction::Type::CANCEL) {
                        const bool ok = CancelRouteTileDownload();
                        route_tile_snapshot = GetRouteTileDownloadSnapshot();
                        if (UpdateStatusText(ui, ok ? "已取消路线瓦片下载" : "取消路线瓦片下载失败")) {
                            ui_dirty = true;
                        }
                    } else if (action.type == RouteTileDownloadAction::Type::DELETE_ROUTE) {
                        SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                        const bool ok = DeleteRouteTileData();
                        route_tile_snapshot = GetRouteTileDownloadSnapshot();
                        if (UpdateStatusText(ui, ok ? "已删除路线瓦片" : "删除路线瓦片失败")) {
                            ui_dirty = true;
                        }
                    }
                }

                if (event.button.x >= kSearchPanelX &&
                    GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH)) {
                    const auto action = HandleRouteSearchPageClick(event.button.x - kSearchPanelX, event.button.y,
                                                                   kSearchPanelWidth, kMapHeight,
                                                                   route_search_snapshot, route_search_ui_state);
                    if (action.type == RouteSearchPageAction::Type::FOCUS_FIELD) {
                        SDL_StartTextInput();
                    } else if (action.type == RouteSearchPageAction::Type::RUN_ROUTE) {
                        RunRouteSearchWalking();
                        route_search_snapshot = GetRouteSearchSnapshot();
                        if (UpdateStatusText(ui, "步行路线规划已触发")) ui_dirty = true;
                    } else if (action.type == RouteSearchPageAction::Type::RUN_RIDE_ROUTE) {
                        RunRouteSearchRiding();
                        route_search_snapshot = GetRouteSearchSnapshot();
                        if (UpdateStatusText(ui, "骑行路线规划已触发")) ui_dirty = true;
                    } else if (action.type == RouteSearchPageAction::Type::RUN_TRANSIT_ROUTE) {
                        RunRouteSearchTransit();
                        route_search_snapshot = GetRouteSearchSnapshot();
                        if (UpdateStatusText(ui, "公交路线规划已触发")) ui_dirty = true;
                    } else if (action.type == RouteSearchPageAction::Type::RUN_MOTO_ROUTE) {
                        RunRouteSearchMotorcycle();
                        route_search_snapshot = GetRouteSearchSnapshot();
                        if (UpdateStatusText(ui, "摩托路线规划已触发")) ui_dirty = true;
                    } else if (action.type == RouteSearchPageAction::Type::SELECT_LINE_STYLE) {
                        SDL_StopTextInput();
                        SetRouteSearchDashed(action.dashed);
                        route_search_snapshot = GetRouteSearchSnapshot();
                        UpdateStatusText(ui, action.dashed ? "路线样式: 虚线" : "路线样式: 实线");
                        ui_dirty = true;
                    } else if (action.type == RouteSearchPageAction::Type::SELECT_MODE) {
                        SDL_StopTextInput();
                        ui_dirty = true;
                    } else {
                        SDL_StopTextInput();
                    }
                }
                if (event.button.x >= kSearchPanelX &&
                    GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::POI_SEARCH)) {
                    const auto action = HandlePoiSearchPageClick(event.button.x - kSearchPanelX, event.button.y,
                                                                 kSearchPanelWidth, kMapHeight,
                                                                 poi_search_snapshot, poi_search_ui_state);
                    if (action.type == PoiSearchPageAction::Type::FOCUS_FIELD) {
                        SDL_StartTextInput();
                    } else if (action.type == PoiSearchPageAction::Type::RUN_POI) {
                        poi_search_ui_state.list_scroll_index = 0;
                        RunPoiSearchNearby();
                        poi_search_snapshot = GetPoiSearchSnapshot();
                        if (UpdateStatusText(ui, "POI搜索已触发")) ui_dirty = true;
                    } else if (action.type == PoiSearchPageAction::Type::SELECT_RESULT) {
                        SelectPoiSearchResult(action.selected_index);
                        poi_search_snapshot = GetPoiSearchSnapshot();
                        if (UpdateStatusText(ui, "已定位到: " +
                            (action.selected_index >= 0 &&
                             action.selected_index < static_cast<int>(poi_search_snapshot.results.size())
                                 ? poi_search_snapshot.results[static_cast<size_t>(action.selected_index)].name
                                 : ""))) {
                            ui_dirty = true;
                        }
                    } else {
                        SDL_StopTextInput();
                    }
                }
                if (event.button.x >= kSearchPanelX &&
                    GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH)) {
                    const auto action = HandleGeocodeSearchPageClick(event.button.x - kSearchPanelX, event.button.y,
                                                                     kSearchPanelWidth, kMapHeight,
                                                                     geocode_search_snapshot, geocode_search_ui_state);
                    if (action.type == GeocodeSearchPageAction::Type::FOCUS_FIELD) {
                        SDL_StartTextInput();
                    } else if (action.type == GeocodeSearchPageAction::Type::RUN_SEARCH) {
                        geocode_search_ui_state.list_scroll_index = 0;
                        RunGeocodeSearch();
                        geocode_search_snapshot = GetGeocodeSearchSnapshot();
                        if (UpdateStatusText(ui, "地名搜索已触发")) ui_dirty = true;
                    } else if (action.type == GeocodeSearchPageAction::Type::SELECT_RESULT) {
                        SelectGeocodeSearchResult(action.selected_index);
                        geocode_search_snapshot = GetGeocodeSearchSnapshot();
                        if (UpdateStatusText(ui, "已定位到: " +
                            (action.selected_index >= 0 &&
                             action.selected_index < static_cast<int>(geocode_search_snapshot.results.size())
                                 ? geocode_search_snapshot.results[static_cast<size_t>(action.selected_index)].name
                                 : ""))) {
                            ui_dirty = true;
                        }
                    } else {
                        SDL_StopTextInput();
                    }
                }
                if (PointInRect(event.button.x, event.button.y, zoom_button_rect)) {
                    g_view_scale_mode = (g_view_scale_mode == ViewScaleMode::FitScreen)
                                            ? ViewScaleMode::Default
                                            : ViewScaleMode::FitScreen;
                    ApplyViewScale(window, renderer);
                    RequestFullFrameRepaint(ui_dirty, ui_waiting_render);
                    UpdateStatusText(ui, g_view_scale_mode == ViewScaleMode::FitScreen
                                             ? "已适配屏幕（等比放大）"
                                             : "已还原默认大小");
                    ui_dirty = true;
                } else if (PointInRect(event.button.x, event.button.y, list_rect)) {
                    int row = (event.button.y - list_rect.y) / kRowHeight;
                    int idx = ui.scroll_index + row;
                    if (idx >= 0 && idx < static_cast<int>(demos.size())) {
                        if (ui.selected_index != idx) {
                            ui.selected_index = idx;
                            ui_dirty = true;
                        }
                        if (UpdateStatusText(ui, "已选中: " + demos[idx].name)) {
                            ui_dirty = true;
                        }
                    }
                } else if (PointInRect(event.button.x, event.button.y, button_rect)) {
                    if (!IsMapReady()) {
                        if (UpdateStatusText(ui, "地图尚未初始化完成")) {
                            ui_dirty = true;
                        }
                    } else {
                        bool ok = RunMapDemoById(demos[ui.selected_index].id);
                        if (ok && demos[ui.selected_index].id ==
                                      static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD)) {
                            offline_scroll_index = 0;
                            offline_snapshot = GetOfflineDownloadSnapshot();
                            offline_page_ui_state.city_list_mode = OfflineCityListMode::ALL;
                            offline_search_input_active = false;
                            offline_search_applied_text.clear();
                            offline_page_ui_state.search_input_text.clear();
                            offline_page_ui_state.search_input_focused = false;
                            offline_page_ui_state.show_no_match_tip = false;
                            offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                                offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                            SDL_StopTextInput();
                        }
                        if (ok && demos[ui.selected_index].id ==
                                      static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD)) {
                            route_tile_ui_state = RouteTileDownloadUiState{};
                            route_tile_snapshot = GetRouteTileDownloadSnapshot();
                            route_text_input_active = false;
                            SDL_StopTextInput();
                        }
                        if (ok && demos[ui.selected_index].id ==
                                      static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH)) {
                            route_search_ui_state = RouteSearchPageUiState{};
                            route_search_snapshot = GetRouteSearchSnapshot();
                            SDL_StopTextInput();
                        }
                        if (ok && demos[ui.selected_index].id ==
                                      static_cast<int>(MapRuntime::DemoId::POI_SEARCH)) {
                            poi_search_ui_state = PoiSearchPageUiState{};
                            poi_search_ui_state.list_scroll_index = 0;
                            poi_search_snapshot = GetPoiSearchSnapshot();
                            SDL_StopTextInput();
                        }
                        if (ok && demos[ui.selected_index].id ==
                                      static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH)) {
                            geocode_search_ui_state = GeocodeSearchPageUiState{};
                            geocode_search_ui_state.list_scroll_index = 0;
                            geocode_search_snapshot = GetGeocodeSearchSnapshot();
                            SDL_StopTextInput();
                        }
                        if (ok && demos[ui.selected_index].id ==
                                      static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE)) {
                            reverse_geocode_ui_state = ReverseGeocodeUiState{};
                            reverse_geocode_snapshot = GetReverseGeocodeSnapshot();
                            reverse_geocode_text_input_active = false;
                            SDL_StopTextInput();
                        }
                        if (ok && demos[ui.selected_index].id ==
                                      static_cast<int>(MapRuntime::DemoId::MECP_DEMO)) {
                            mecp_ui_state = MecpPageUiState{};
                            mecp_snapshot = GetMecpSnapshot();
                            mecp_text_input_active = false;
                            SDL_StopTextInput();
                        }
                        if (ok) {
                            // 布局尺寸随 Demo 变化（搜索/底栏/仅地图），统一经 ApplyViewScale 应用当前缩放。
                            ApplyViewScale(window, renderer);
                            RequestFullFrameRepaint(ui_dirty, ui_waiting_render);
                            if (UpdateStatusText(ui, "执行成功: " + demos[ui.selected_index].name)) {
                                ui_dirty = true;
                            }
                        } else {
                            if (UpdateStatusText(ui, std::string("执行失败: ") + GetMapStatus())) {
                                ui_dirty = true;
                            }
                        }
                    } 
                } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH) &&
                           HandleRouteNaviDemoClick(event.button.x, event.button.y, &route_navi_status)) {
                    UpdateStatusText(ui, route_navi_status);
                    ui_dirty = true;
                } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI) &&
                                               PointInRect(event.button.x, event.button.y, navi_pause_rect)) {
                                ToggleWalkingRouteNaviPause();
                            if (UpdateStatusText(ui, IsWalkingRouteNaviPaused() ? "导航已暂停" : "导航已继续")) {
                                ui_dirty = true;
                            }
                } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI) &&
                                               PointInRect(event.button.x, event.button.y, navi_start_rect)) {
                            if (ApplyNaviSimPointIntervalFromText(navi_interval_input_text)) {
                                StartWalkingRouteNavi();
                                if (UpdateStatusText(ui, GetMapStatus())) {
                                    ui_dirty = true;
                                }
                            } else if (UpdateStatusText(ui, "格式错误: 点间距需为正数(m)")) {
                                ui_dirty = true;
                            }
                } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI) &&
                                               PointInRect(event.button.x, event.button.y, navi_track_rect)) {
                            if (ApplyNaviSimPointIntervalFromText(navi_interval_input_text)) {
                                StartWalkingRouteNaviWithTrack();
                                if (UpdateStatusText(ui, GetMapStatus())) {
                                    ui_dirty = true;
                                }
                            } else if (UpdateStatusText(ui, "格式错误: 点间距需为正数(m)")) {
                                ui_dirty = true;
                            }
                } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI) &&
                           PointInRect(event.button.x, event.button.y, navi_interval_input_rect)) {
                    navi_interval_text_input_active = true;
                    coord_text_input_active = false;
                    zoom_text_input_active = false;
                    rotate_text_input_active = false;
                    SDL_StartTextInput();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, zoomin_rect)) {
                    MapZoomIn();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, zoomout_rect)) {
                    MapZoomOut();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, rotate_plus_rect)) {
                    MapRotateBy(M_PI / 2.0);
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, rotate_minus_rect)) {
                    MapRotateBy(-M_PI / 2.0);
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, rotate_plus30_rect)) {
                    MapRotateBy(M_PI / 6.0);
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, rotate_minus30_rect)) {
                    MapRotateBy(-M_PI / 6.0);
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, rotate_input_rect)) {
                    rotate_text_input_active = true;
                    zoom_text_input_active = false;
                    coord_text_input_active = false;
                    navi_interval_text_input_active = false;
                    SDL_StartTextInput();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, set_rotate_rect)) {
                    double angle = 0.0;
                    if (std::sscanf(rotate_input_text.c_str(), "%lf", &angle) == 1) {
                        MapSetRotationAngle(angle);
                        UpdateStatusText(ui, "旋转角已设置");
                    } else {
                        UpdateStatusText(ui, "格式错误: angle");
                    }
                    rotate_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, zoom_input_rect)) {
                    zoom_text_input_active = true;
                    rotate_text_input_active = false;
                    coord_text_input_active = false;
                    navi_interval_text_input_active = false;
                    SDL_StartTextInput();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, set_zoom_rect)) {
                    float zoom = 0.0f;
                    if (std::sscanf(zoom_input_text.c_str(), "%f", &zoom) == 1) {
                        MapSetZoomLevel(zoom);
                        if (UpdateStatusText(ui, "缩放级别已设置")) ui_dirty = true;
                    } else {
                        if (UpdateStatusText(ui, "格式错误: zoom")) ui_dirty = true;
                    }
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, coord_input_rect)) {
                    coord_text_input_active = true;
                    zoom_text_input_active = false;
                    rotate_text_input_active = false;
                    navi_interval_text_input_active = false;
                    SDL_StartTextInput();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, set_center_rect)) {
                    double lat = 0.0, lng = 0.0;
                    if (std::sscanf(coord_input_text.c_str(), "%lf,%lf", &lat, &lng) == 2) {
                        MapSetCenterPoint(lng, lat);
                        if (UpdateStatusText(ui, "中心点已设置")) ui_dirty = true;
                    } else {
                        if (UpdateStatusText(ui, "格式错误: lat,lng")) ui_dirty = true;
                    }
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, style_light_rect)) {
                    map_style_selected = 0;
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, style_dark_rect)) {
                    map_style_selected = 1;
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, style_apply_rect)) {
                    MapSetStyle(map_style_selected);
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, scale_control_checkbox_rect)) {
                    show_scale_control = !show_scale_control;
                    MapShowScaleControl(show_scale_control);
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, style_path_input_rect)) {
                    if (!style_path_text.empty()) {
                        CopyTextToClipboard(style_path_text);
                    }
                    style_path_input_active = true;
                    coord_text_input_active = false;
                    zoom_text_input_active = false;
                    rotate_text_input_active = false;
                    SDL_StartTextInput();
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, style_path_browse_rect)) {
                    style_path_input_active = false;
                    SDL_StopTextInput();
#ifdef __APPLE__
                    {
                        char exe_buf[1024];
                        uint32_t exe_size = sizeof(exe_buf);
                        std::string default_dir = ".";
                        if (_NSGetExecutablePath(exe_buf, &exe_size) == 0) {
                            char* real = realpath(exe_buf, nullptr);
                            if (real) {
                                default_dir = real;
                                auto pos = default_dir.rfind('/');
                                if (pos != std::string::npos) default_dir = default_dir.substr(0, pos);
                                free(real);
                            }
                        }
                        std::string cmd = "osascript -e 'POSIX path of (choose file with prompt \"选择样式文件\" default location POSIX file \"" + default_dir + "\")'";
                        FILE* fp = popen(cmd.c_str(), "r");
                        if (fp) {
                            char buf[1024];
                            if (fgets(buf, sizeof(buf), fp)) {
                                style_path_text = buf;
                                while (!style_path_text.empty() && (style_path_text.back() == '\n' || style_path_text.back() == '\r')) {
                                    style_path_text.pop_back();
                                }   
                            }
                            pclose(fp);
                        }
                    }
#endif
                    ui_dirty = true;
                } else if (IsBottomPanelDemo() &&
                           PointInRect(event.button.x, event.button.y, style_path_apply_rect)) {
                    if (!style_path_text.empty()) {
                        MapSetStylePath(style_path_text);
                    }
                    ui_dirty = true;
                } else if (coord_text_input_active || zoom_text_input_active || rotate_text_input_active ||
                           style_path_input_active || navi_interval_text_input_active) {
                    coord_text_input_active = false;
                    zoom_text_input_active = false;
                    rotate_text_input_active = false;
                    style_path_input_active = false;
                    if (navi_interval_text_input_active) {
                        (void)ApplyNaviSimPointIntervalFromText(navi_interval_input_text);
                    }
                    navi_interval_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_MOUSEWHEEL) {
                if (PointInRect(mouse_x, mouse_y, list_rect)) {
                    int max_scroll = std::max(0, static_cast<int>(demos.size()) - kListVisibleCount);
                    int old_scroll_index = ui.scroll_index;
                    if (event.wheel.y < 0) {
                        ui.scroll_index = std::min(max_scroll, ui.scroll_index + 1);
                    } else if (event.wheel.y > 0) {
                        ui.scroll_index = std::max(0, ui.scroll_index - 1);
                    }
                    if (ui.scroll_index != old_scroll_index) {
                        ui_dirty = true;
                    }
                } else if (mouse_x < kMapWidth && mouse_y < kMapHeight &&
                           GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD)) {
                    int next_scroll = UpdateOfflineDownloadScroll(
                        mouse_x, mouse_y, event.wheel.y, offline_scroll_index,
                        static_cast<int>(offline_filtered_snapshot.cities.size()), kMapWidth, kMapHeight);
                    if (next_scroll != offline_scroll_index) {
                        offline_scroll_index = next_scroll;
                        ui_dirty = true;
                    }
                } else if (mouse_x < kMapWidth && mouse_y < kMapHeight &&
                           GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MECP_DEMO)) {
                    // estimate content height: fixed sections + log lines
                    const int mecp_content_h = 600 +
                        static_cast<int>(mecp_snapshot.log_lines.size()) * 22;
                    int next_page = UpdateMecpPageScroll(
                        event.wheel.y, mecp_ui_state.page_scroll_offset, mecp_content_h, kMapHeight);
                    if (next_page != mecp_ui_state.page_scroll_offset) {
                        mecp_ui_state.page_scroll_offset = next_page;
                        ui_dirty = true;
                    }
                } else if (mouse_x < kMapWidth && mouse_y < kMapHeight &&
                           GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE)) {
                    int next_scroll = UpdateReverseGeocodeScroll(
                        mouse_x, mouse_y, event.wheel.y, reverse_geocode_ui_state.body_scroll_index,
                        static_cast<int>(reverse_geocode_snapshot.body_lines.size()), kMapWidth, kMapHeight);
                    if (next_scroll != reverse_geocode_ui_state.body_scroll_index) {
                        reverse_geocode_ui_state.body_scroll_index = next_scroll;
                        ui_dirty = true;
                    }
                } else if (mouse_x < kMapWidth && mouse_y < kMapHeight &&
                           GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD)) {
                    int next_scroll = UpdateRouteTileDownloadScroll(
                        mouse_x, mouse_y, event.wheel.y, route_tile_ui_state.log_scroll_index,
                        static_cast<int>(route_tile_snapshot.log_lines.size()), kMapWidth, kMapHeight);
                    if (next_scroll != route_tile_ui_state.log_scroll_index) {
                        route_tile_ui_state.log_scroll_index = next_scroll;
                        ui_dirty = true;
                    }
                } else if (mouse_x >= kSearchPanelX && mouse_y < kMapHeight &&
                           GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::POI_SEARCH)) {
                    poi_search_snapshot = GetPoiSearchSnapshot();
                    int next_scroll = UpdatePoiSearchListScroll(
                        mouse_x, mouse_y, event.wheel.y, poi_search_ui_state.list_scroll_index,
                        static_cast<int>(poi_search_snapshot.results.size()),
                        kSearchPanelX, kSearchPanelWidth, kMapHeight);
                    if (next_scroll != poi_search_ui_state.list_scroll_index) {
                        poi_search_ui_state.list_scroll_index = next_scroll;
                        ui_dirty = true;
                    }
                } else if (mouse_x >= kSearchPanelX && mouse_y < kMapHeight &&
                           GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH)) {
                    geocode_search_snapshot = GetGeocodeSearchSnapshot();
                    int next_scroll = UpdateGeocodeSearchListScroll(
                        mouse_x, mouse_y, event.wheel.y, geocode_search_ui_state.list_scroll_index,
                        static_cast<int>(geocode_search_snapshot.results.size()),
                        kSearchPanelX, kSearchPanelWidth, kMapHeight);
                    if (next_scroll != geocode_search_ui_state.list_scroll_index) {
                        geocode_search_ui_state.list_scroll_index = next_scroll;
                        ui_dirty = true;
                    }
                }
                else if (mouse_x < kMapWidth && mouse_y < kMapHeight && event.wheel.y != 0 && !rotation_active
                         && !IsConsoleLeftPanelDemo()) {
                    // 每格 40°，SDK 中正好缩放一级
                    constexpr float kRadiansPerTick = static_cast<float>(40.0 * M_PI / 180.0);
                    const float angle = std::abs(event.wheel.y) * kRadiansPerTick;
                    const bool clockwise = event.wheel.y > 0;
                    (void)OnMapRotationStart(angle, clockwise);
                    (void)OnMapRotation(angle, clockwise);
                    (void)OnMapRotationEnd(angle, clockwise);
                    ui_dirty = true;
                }
            } else if (event.type == SDL_TEXTINPUT && style_path_input_active) {
                style_path_text += event.text.text;
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MECP_DEMO) &&
                       mecp_text_input_active) {
                if (HandleMecpTextInput(event.text.text, mecp_ui_state)) {
                    ui_dirty = true;
                }
            } else if (event.type == SDL_TEXTINPUT && coord_text_input_active) {
                coord_input_text += event.text.text;
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT && zoom_text_input_active) {
                zoom_input_text += event.text.text;
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT && rotate_text_input_active) {
                rotate_input_text += event.text.text;
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT && navi_interval_text_input_active) {
                navi_interval_input_text += event.text.text;
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD) &&
                       offline_search_input_active) {
                offline_page_ui_state.search_input_text += event.text.text;
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE) &&
                       reverse_geocode_text_input_active) {
                if (HandleReverseGeocodeTextInput(event.text.text, reverse_geocode_ui_state)) {
                    ui_dirty = true;
                }
            } else if (event.type == SDL_TEXTINPUT &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD) &&
                       route_text_input_active) {
                if (HandleRouteTileDownloadTextInput(event.text.text, route_tile_snapshot, route_tile_ui_state)) {
                    SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                    ui_dirty = true;
                }
            } else if (event.type == SDL_TEXTINPUT &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH) &&
                       route_search_ui_state.focused_field != RouteSearchInputField::NONE) {
                const std::string appended = event.text.text;
                switch (route_search_ui_state.focused_field) {
                case RouteSearchInputField::ROUTE_FROM:
                    SetRouteSearchFrom((route_search_snapshot.route_from + appended).c_str()); break;
                case RouteSearchInputField::ROUTE_TO:
                    SetRouteSearchTo((route_search_snapshot.route_to + appended).c_str()); break;
                case RouteSearchInputField::RIDE_ROUTE_FROM:
                    SetRouteSearchRideFrom((route_search_snapshot.ride_route_from + appended).c_str()); break;
                case RouteSearchInputField::RIDE_ROUTE_TO:
                    SetRouteSearchRideTo((route_search_snapshot.ride_route_to + appended).c_str()); break;
                case RouteSearchInputField::TRANSIT_CITY:
                    SetRouteSearchTransitCity((route_search_snapshot.transit_city + appended).c_str()); break;
                case RouteSearchInputField::TRANSIT_ROUTE_FROM:
                    SetRouteSearchTransitFrom((route_search_snapshot.transit_route_from + appended).c_str()); break;
                case RouteSearchInputField::TRANSIT_ROUTE_TO:
                    SetRouteSearchTransitTo((route_search_snapshot.transit_route_to + appended).c_str()); break;
                case RouteSearchInputField::MOTO_ROUTE_FROM:
                    SetRouteSearchMotoFrom((route_search_snapshot.moto_route_from + appended).c_str()); break;
                case RouteSearchInputField::MOTO_ROUTE_TO:
                    SetRouteSearchMotoTo((route_search_snapshot.moto_route_to + appended).c_str()); break;
                default: break;
                }
                route_search_snapshot = GetRouteSearchSnapshot();
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::POI_SEARCH) &&
                       poi_search_ui_state.focused_field != PoiSearchInputField::NONE) {
                const std::string appended = event.text.text;
                switch (poi_search_ui_state.focused_field) {
                case PoiSearchInputField::POI_KEYWORD:
                    SetPoiSearchKeyword((poi_search_snapshot.poi_keyword + appended).c_str()); break;
                case PoiSearchInputField::POI_CENTER:
                    SetPoiSearchCenter((poi_search_snapshot.poi_center + appended).c_str()); break;
                case PoiSearchInputField::POI_RADIUS:
                    SetPoiSearchRadius((poi_search_snapshot.poi_radius + appended).c_str()); break;
                default: break;
                }
                poi_search_snapshot = GetPoiSearchSnapshot();
                ui_dirty = true;
            } else if (event.type == SDL_TEXTINPUT &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH) &&
                       geocode_search_ui_state.focused_field != GeocodeSearchInputField::NONE) {
                const std::string appended = event.text.text;
                switch (geocode_search_ui_state.focused_field) {
                case GeocodeSearchInputField::KEYWORD:
                    SetGeocodeSearchKeyword((geocode_search_snapshot.keyword + appended).c_str()); break;
                case GeocodeSearchInputField::CITY:
                    SetGeocodeSearchCity((geocode_search_snapshot.city + appended).c_str()); break;
                default: break;
                }
                geocode_search_snapshot = GetGeocodeSearchSnapshot();
                ui_dirty = true;
            } else if (event.type == SDL_KEYDOWN && style_path_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!style_path_text.empty()) {
                        style_path_text.pop_back();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_v && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (AppendClipboardText(style_path_text)) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    style_path_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN && coord_text_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!coord_input_text.empty()) {
                        coord_input_text.pop_back();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_c && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    (void)CopyTextToClipboard(coord_input_text);
                } else if (event.key.keysym.sym == SDLK_v && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (AppendClipboardText(coord_input_text)) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_x && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (CopyTextToClipboard(coord_input_text)) {
                        coord_input_text.clear();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    coord_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    double lat = 0.0, lng = 0.0;
                    if (std::sscanf(coord_input_text.c_str(), "%lf,%lf", &lat, &lng) == 2) {
                        MapSetCenterPoint(lng, lat);
                        if (UpdateStatusText(ui, "中心点已设置")) ui_dirty = true;
                    } else {
                        if (UpdateStatusText(ui, "格式错误: lat,lng")) ui_dirty = true;
                    }
                    coord_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN && zoom_text_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!zoom_input_text.empty()) {
                        zoom_input_text.pop_back();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_c && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    (void)CopyTextToClipboard(zoom_input_text);
                } else if (event.key.keysym.sym == SDLK_v && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (AppendClipboardText(zoom_input_text)) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_x && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (CopyTextToClipboard(zoom_input_text)) {
                        zoom_input_text.clear();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    zoom_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    float zoom = 0.0f;
                    if (std::sscanf(zoom_input_text.c_str(), "%f", &zoom) == 1) {
                        MapSetZoomLevel(zoom);
                        if (UpdateStatusText(ui, "缩放级别已设置")) ui_dirty = true;
                    } else {
                        if (UpdateStatusText(ui, "格式错误: zoom")) ui_dirty = true;
                    }
                    zoom_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN && rotate_text_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!rotate_input_text.empty()) {
                        rotate_input_text.pop_back();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_c && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    (void)CopyTextToClipboard(rotate_input_text);
                } else if (event.key.keysym.sym == SDLK_v && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (AppendClipboardText(rotate_input_text)) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_x && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (CopyTextToClipboard(rotate_input_text)) {
                        rotate_input_text.clear();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    rotate_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    double angle = 0.0;
                    if (std::sscanf(rotate_input_text.c_str(), "%lf", &angle) == 1) {
                        MapSetRotationAngle(angle);
                        if (UpdateStatusText(ui, "旋转角已设置")) ui_dirty = true;
                    } else {
                        if (UpdateStatusText(ui, "格式错误: angle")) ui_dirty = true;
                    }
                    rotate_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN && navi_interval_text_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!navi_interval_input_text.empty()) {
                        navi_interval_input_text.pop_back();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    navi_interval_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    if (ApplyNaviSimPointIntervalFromText(navi_interval_input_text)) {
                        if (UpdateStatusText(ui, "点间距已设置: " + std::to_string(GetNaviSimPointIntervalM()) + "m")) {
                            ui_dirty = true;
                        }
                    } else if (UpdateStatusText(ui, "格式错误: 点间距需为正数(m)")) {
                        ui_dirty = true;
                    }
                    navi_interval_text_input_active = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD) &&
                       offline_search_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!offline_page_ui_state.search_input_text.empty()) {
                        offline_page_ui_state.search_input_text =
                            Utf8PopBack(offline_page_ui_state.search_input_text);
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_c && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    (void)CopyTextToClipboard(offline_page_ui_state.search_input_text);
                } else if (event.key.keysym.sym == SDLK_v && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (AppendClipboardText(offline_page_ui_state.search_input_text)) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_x && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (CopyTextToClipboard(offline_page_ui_state.search_input_text)) {
                        offline_page_ui_state.search_input_text.clear();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    offline_search_input_active = false;
                    offline_page_ui_state.search_input_focused = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    offline_search_applied_text = offline_page_ui_state.search_input_text;
                    offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                        offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
                    offline_page_ui_state.show_no_match_tip =
                        (!offline_search_applied_text.empty() && offline_filtered_snapshot.cities.empty());
                    offline_scroll_index = 0;
                    offline_search_input_active = false;
                    offline_page_ui_state.search_input_focused = false;
                    SDL_StopTextInput();
                    if (offline_page_ui_state.show_no_match_tip) {
                        if (UpdateStatusText(ui, "没有对应的离线包")) ui_dirty = true;
                    } else {
                        if (UpdateStatusText(ui, offline_search_applied_text.empty()
                                                    ? "显示全部离线包"
                                                    : ("匹配离线包: " + offline_search_applied_text))) {
                            ui_dirty = true;
                        }
                    }
                }
            } else if (event.type == SDL_KEYDOWN &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE) &&
                       reverse_geocode_text_input_active) {
                auto& active_reverse_text = reverse_geocode_ui_state.lat_input_focused
                    ? reverse_geocode_ui_state.lat_text
                    : reverse_geocode_ui_state.lon_text;
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (HandleReverseGeocodeBackspace(reverse_geocode_ui_state)) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_c && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    (void)CopyTextToClipboard(active_reverse_text);
                } else if (event.key.keysym.sym == SDLK_v && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (AppendClipboardText(active_reverse_text)) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_x && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (CopyTextToClipboard(active_reverse_text)) {
                        active_reverse_text.clear();
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    reverse_geocode_text_input_active = false;
                    reverse_geocode_ui_state.lat_input_focused = false;
                    reverse_geocode_ui_state.lon_input_focused = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    double lat = 0.0;
                    double lon = 0.0;
                    if (std::sscanf(reverse_geocode_ui_state.lat_text.c_str(), "%lf", &lat) != 1 ||
                        std::sscanf(reverse_geocode_ui_state.lon_text.c_str(), "%lf", &lon) != 1) {
                        if (UpdateStatusText(ui, "格式错误: 请输入有效经纬度")) {
                            ui_dirty = true;
                        }
                    } else {
                        RequestReverseGeocodeSearch(lat, lon);
                        reverse_geocode_snapshot = GetReverseGeocodeSnapshot();
                        if (UpdateStatusText(ui, "已发起逆地理编码请求")) {
                            ui_dirty = true;
                        }
                    }
                    reverse_geocode_text_input_active = false;
                    reverse_geocode_ui_state.lat_input_focused = false;
                    reverse_geocode_ui_state.lon_input_focused = false;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MECP_DEMO) &&
                       mecp_text_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (HandleMecpBackspace(mecp_ui_state)) ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_ESCAPE ||
                           event.key.keysym.sym == SDLK_RETURN ||
                           event.key.keysym.sym == SDLK_KP_ENTER) {
                    mecp_text_input_active = false;
                    mecp_ui_state.focused_field = MecpInputField::NONE;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD) &&
                       route_text_input_active) {
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (HandleRouteTileDownloadBackspace(route_tile_snapshot)) {
                        SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                        route_tile_ui_state.replace_on_next_input = false;
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_c && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    (void)CopyTextToClipboard(route_tile_snapshot.route_path);
                } else if (event.key.keysym.sym == SDLK_v && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (AppendClipboardText(route_tile_snapshot.route_path)) {
                        SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                        route_tile_ui_state.replace_on_next_input = false;
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_x && IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (CopyTextToClipboard(route_tile_snapshot.route_path)) {
                        route_tile_snapshot.route_path.clear();
                        SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                        route_tile_ui_state.replace_on_next_input = false;
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    route_tile_snapshot.route_path = route_tile_ui_state.path_before_edit;
                    SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                    route_text_input_active = false;
                    route_tile_ui_state.path_input_focused = false;
                    route_tile_ui_state.replace_on_next_input = false;
                    route_tile_ui_state.path_before_edit.clear();
                    SDL_StopTextInput();
                    if (UpdateStatusText(ui, "已取消路径编辑")) {
                        ui_dirty = true;
                    }
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    SetRouteTileDownloadPath(route_tile_snapshot.route_path.c_str());
                    const bool ok = StartRouteTileDownload();
                    route_tile_snapshot = GetRouteTileDownloadSnapshot();
                    route_text_input_active = false;
                    route_tile_ui_state.path_input_focused = false;
                    route_tile_ui_state.replace_on_next_input = false;
                    route_tile_ui_state.path_before_edit.clear();
                    SDL_StopTextInput();
                    if (UpdateStatusText(ui, ok ? "路线瓦片开始下载" : "路线瓦片下载失败")) {
                        ui_dirty = true;
                    }
                }
            } else if (event.type == SDL_KEYDOWN &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH) &&
                       route_search_ui_state.focused_field != RouteSearchInputField::NONE) {
                auto get_route_search_field_text = [&]() -> std::string {
                    switch (route_search_ui_state.focused_field) {
                    case RouteSearchInputField::ROUTE_FROM: return route_search_snapshot.route_from;
                    case RouteSearchInputField::ROUTE_TO: return route_search_snapshot.route_to;
                    case RouteSearchInputField::RIDE_ROUTE_FROM: return route_search_snapshot.ride_route_from;
                    case RouteSearchInputField::RIDE_ROUTE_TO: return route_search_snapshot.ride_route_to;
                    case RouteSearchInputField::TRANSIT_CITY: return route_search_snapshot.transit_city;
                    case RouteSearchInputField::TRANSIT_ROUTE_FROM: return route_search_snapshot.transit_route_from;
                    case RouteSearchInputField::TRANSIT_ROUTE_TO: return route_search_snapshot.transit_route_to;
                    case RouteSearchInputField::MOTO_ROUTE_FROM: return route_search_snapshot.moto_route_from;
                    case RouteSearchInputField::MOTO_ROUTE_TO: return route_search_snapshot.moto_route_to;
                    default: return "";
                    }
                };
                auto set_route_search_field_text = [&](const std::string& text) {
                    switch (route_search_ui_state.focused_field) {
                    case RouteSearchInputField::ROUTE_FROM: SetRouteSearchFrom(text.c_str()); break;
                    case RouteSearchInputField::ROUTE_TO: SetRouteSearchTo(text.c_str()); break;
                    case RouteSearchInputField::RIDE_ROUTE_FROM: SetRouteSearchRideFrom(text.c_str()); break;
                    case RouteSearchInputField::RIDE_ROUTE_TO: SetRouteSearchRideTo(text.c_str()); break;
                    case RouteSearchInputField::TRANSIT_CITY: SetRouteSearchTransitCity(text.c_str()); break;
                    case RouteSearchInputField::TRANSIT_ROUTE_FROM: SetRouteSearchTransitFrom(text.c_str()); break;
                    case RouteSearchInputField::TRANSIT_ROUTE_TO: SetRouteSearchTransitTo(text.c_str()); break;
                    case RouteSearchInputField::MOTO_ROUTE_FROM: SetRouteSearchMotoFrom(text.c_str()); break;
                    case RouteSearchInputField::MOTO_ROUTE_TO: SetRouteSearchMotoTo(text.c_str()); break;
                    default: break;
                    }
                    route_search_snapshot = GetRouteSearchSnapshot();
                };
                if (IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (event.key.keysym.sym == SDLK_c) {
                        (void)CopyTextToClipboard(get_route_search_field_text());
                    } else if (event.key.keysym.sym == SDLK_v) {
                        std::string text = get_route_search_field_text();
                        if (AppendClipboardText(text)) {
                            set_route_search_field_text(text);
                            ui_dirty = true;
                        }
                    } else if (event.key.keysym.sym == SDLK_x) {
                        const std::string text = get_route_search_field_text();
                        if (CopyTextToClipboard(text)) {
                            set_route_search_field_text("");
                            ui_dirty = true;
                        }
                    }
                } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    set_route_search_field_text(Utf8PopBack(get_route_search_field_text()));
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_ESCAPE ||
                           event.key.keysym.sym == SDLK_RETURN ||
                           event.key.keysym.sym == SDLK_KP_ENTER) {
                    route_search_ui_state.focused_field = RouteSearchInputField::NONE;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::POI_SEARCH) &&
                       poi_search_ui_state.focused_field != PoiSearchInputField::NONE) {
                auto get_poi_search_field_text = [&]() -> std::string {
                    switch (poi_search_ui_state.focused_field) {
                    case PoiSearchInputField::POI_KEYWORD: return poi_search_snapshot.poi_keyword;
                    case PoiSearchInputField::POI_CENTER: return poi_search_snapshot.poi_center;
                    case PoiSearchInputField::POI_RADIUS: return poi_search_snapshot.poi_radius;
                    default: return "";
                    }
                };
                auto set_poi_search_field_text = [&](const std::string& text) {
                    switch (poi_search_ui_state.focused_field) {
                    case PoiSearchInputField::POI_KEYWORD: SetPoiSearchKeyword(text.c_str()); break;
                    case PoiSearchInputField::POI_CENTER: SetPoiSearchCenter(text.c_str()); break;
                    case PoiSearchInputField::POI_RADIUS: SetPoiSearchRadius(text.c_str()); break;
                    default: break;
                    }
                    poi_search_snapshot = GetPoiSearchSnapshot();
                };
                if (IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (event.key.keysym.sym == SDLK_c) {
                        (void)CopyTextToClipboard(get_poi_search_field_text());
                    } else if (event.key.keysym.sym == SDLK_v) {
                        std::string text = get_poi_search_field_text();
                        if (AppendClipboardText(text)) {
                            set_poi_search_field_text(text);
                            ui_dirty = true;
                        }
                    } else if (event.key.keysym.sym == SDLK_x) {
                        const std::string text = get_poi_search_field_text();
                        if (CopyTextToClipboard(text)) {
                            set_poi_search_field_text("");
                            ui_dirty = true;
                        }
                    }
                } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    set_poi_search_field_text(Utf8PopBack(get_poi_search_field_text()));
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_ESCAPE ||
                           event.key.keysym.sym == SDLK_RETURN ||
                           event.key.keysym.sym == SDLK_KP_ENTER) {
                    poi_search_ui_state.focused_field = PoiSearchInputField::NONE;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_KEYDOWN &&
                       GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH) &&
                       geocode_search_ui_state.focused_field != GeocodeSearchInputField::NONE) {
                auto get_geocode_search_field_text = [&]() -> std::string {
                    switch (geocode_search_ui_state.focused_field) {
                    case GeocodeSearchInputField::KEYWORD: return geocode_search_snapshot.keyword;
                    case GeocodeSearchInputField::CITY: return geocode_search_snapshot.city;
                    default: return "";
                    }
                };
                auto set_geocode_search_field_text = [&](const std::string& text) {
                    switch (geocode_search_ui_state.focused_field) {
                    case GeocodeSearchInputField::KEYWORD: SetGeocodeSearchKeyword(text.c_str()); break;
                    case GeocodeSearchInputField::CITY: SetGeocodeSearchCity(text.c_str()); break;
                    default: break;
                    }
                    geocode_search_snapshot = GetGeocodeSearchSnapshot();
                };
                if (IsShortcutModifierPressed(event.key.keysym.mod)) {
                    if (event.key.keysym.sym == SDLK_c) {
                        (void)CopyTextToClipboard(get_geocode_search_field_text());
                    } else if (event.key.keysym.sym == SDLK_v) {
                        std::string text = get_geocode_search_field_text();
                        if (AppendClipboardText(text)) {
                            set_geocode_search_field_text(text);
                            ui_dirty = true;
                        }
                    } else if (event.key.keysym.sym == SDLK_x) {
                        const std::string text = get_geocode_search_field_text();
                        if (CopyTextToClipboard(text)) {
                            set_geocode_search_field_text("");
                            ui_dirty = true;
                        }
                    }
                } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    set_geocode_search_field_text(Utf8PopBack(get_geocode_search_field_text()));
                    ui_dirty = true;
                } else if (event.key.keysym.sym == SDLK_ESCAPE ||
                           event.key.keysym.sym == SDLK_RETURN ||
                           event.key.keysym.sym == SDLK_KP_ENTER) {
                    geocode_search_ui_state.focused_field = GeocodeSearchInputField::NONE;
                    SDL_StopTextInput();
                    ui_dirty = true;
                }
            } else if (event.type == SDL_FINGERUP) {
                if (rotation_active && realFingerCount < 2) {
                    (void)OnMapRotationEnd(last_rotation_angle, last_rotation_clockwise);
                    rotation_active = false;
                    ui_dirty = true;
                }
            } else if (event.type == SDL_MULTIGESTURE && realFingerCount == 2 && !IsConsoleLeftPanelDemo()
                       && mouse_x < kMapWidth && mouse_y < kMapHeight) {
                const float dTheta = event.mgesture.dTheta;
                if (!rotation_active && std::abs(dTheta) > 0.002f) {
                    rotation_active = true;
                    last_rotation_angle = std::abs(dTheta);
                    last_rotation_clockwise = dTheta > 0; // 因为是模拟实现旋转，注意macOS 的触摸板是否反转了Y 轴
                    (void)OnMapRotationStart(last_rotation_angle, last_rotation_clockwise);
                } else if (rotation_active && std::abs(dTheta) > 0.002f) {
                    last_rotation_angle = std::abs(dTheta);
                    last_rotation_clockwise = dTheta > 0; // 因为是模拟实现旋转，注意macOS 的触摸板是否反转了Y 轴
                    (void)OnMapRotation(last_rotation_angle, last_rotation_clockwise);
                    ui_dirty = true;
                }
            } else if (event.type == SDL_USEREVENT && event.user.code == 1001) {
                // 防止外部渲染状态残留导致可见区被裁剪
                SDL_RenderSetClipRect(renderer, nullptr);
                SDL_RenderSetViewport(renderer, nullptr);
                // 必须始终 drain 主线程工作队列（离线 RequestVersion、搜索等 HTTP 回调）。
                ProcessMapRenderEvent();
                has_rendered_frame = true;
            }
        }

        if (!default_demo_bootstrapped && IsMapReady()) {
            if (RunMapDemoById(static_cast<int>(MapRuntime::DemoId::DEFAULT_MAP))) {
                UpdateStatusText(ui, "执行成功: 默认地图");
                ui.selected_index = 0; // select DefaultMap entry
            } else {
                UpdateStatusText(ui, std::string("执行失败: ") + GetMapStatus());
            }
            default_demo_bootstrapped = true;
            ui_dirty = true;
        }


        if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD)) {
            route_tile_snapshot = GetRouteTileDownloadSnapshot();
            RenderRouteTileDownloadPage(renderer, item_font, kMapWidth, kMapHeight, route_tile_snapshot, route_tile_ui_state);
            DrawSidePanel(renderer, title_font, item_font, demos, ui);
            FillRendererMargins(renderer, GetCurrentLayoutWidth(), GetCurrentLayoutHeight());
#ifndef _WIN32
            CapturePendingMapScreenshotCommand(renderer);
#endif
            SDL_RenderPresent(renderer);
#ifndef _WIN32
            CompleteCapturedMapScreenshotCommand();
#endif
            ui_dirty = false;
            SDL_Delay(16);
            continue;
        }

        if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE)) {
            reverse_geocode_snapshot = GetReverseGeocodeSnapshot();
            RenderReverseGeocodePage(renderer, item_font, kMapWidth, kMapHeight, reverse_geocode_snapshot,
                                     reverse_geocode_ui_state);
            DrawSidePanel(renderer, title_font, item_font, demos, ui);
            FillRendererMargins(renderer, GetCurrentLayoutWidth(), GetCurrentLayoutHeight());
#ifndef _WIN32
            CapturePendingMapScreenshotCommand(renderer);
#endif
            SDL_RenderPresent(renderer);
#ifndef _WIN32
            CompleteCapturedMapScreenshotCommand();
#endif
            ui_dirty = false;
            SDL_Delay(16);
            continue;
        }

        if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MECP_DEMO)) {
            mecp_snapshot = GetMecpSnapshot();
            RenderMecpPage(renderer, item_font, kMapWidth, kMapHeight, mecp_snapshot, mecp_ui_state);
            DrawSidePanel(renderer, title_font, item_font, demos, ui);
            FillRendererMargins(renderer, GetCurrentLayoutWidth(), GetCurrentLayoutHeight());
#ifndef _WIN32
            CapturePendingMapScreenshotCommand(renderer);
#endif
            SDL_RenderPresent(renderer);
#ifndef _WIN32
            CompleteCapturedMapScreenshotCommand();
#endif
            ui_dirty = false;
            SDL_Delay(16);
            continue;
        }

        if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD)) {
            offline_snapshot = GetOfflineDownloadSnapshot();
            offline_filtered_snapshot = BuildOfflineFilteredSnapshot(
                offline_snapshot, offline_search_applied_text, offline_page_ui_state.city_list_mode);
            offline_page_ui_state.show_no_match_tip =
                (!offline_search_applied_text.empty() && offline_filtered_snapshot.cities.empty());
            RenderOfflineDownloadPage(renderer, item_font, kMapWidth, kMapHeight,
                                      offline_filtered_snapshot, offline_scroll_index, offline_page_ui_state);
            DrawSidePanel(renderer, title_font, item_font, demos, ui);
            FillRendererMargins(renderer, GetCurrentLayoutWidth(), GetCurrentLayoutHeight());
#ifndef _WIN32
            CapturePendingMapScreenshotCommand(renderer);
#endif
            SDL_RenderPresent(renderer);
#ifndef _WIN32
            CompleteCapturedMapScreenshotCommand();
#endif
            ui_dirty = false;
            SDL_Delay(16);
            continue;
        }

        // 仅在本轮事件里完成了实际渲染时再 present，
        // 保持窗口展示”最后一次 RequestRender 的结果”。
        if (has_rendered_frame) {
            SDL_RenderSetClipRect(renderer, nullptr);
            SDL_RenderSetViewport(renderer, nullptr);
            if (simulator::GetWatchStyle().needsViewportMask()) {
                DrawWatchViewportMask(renderer, simulator::GetWatchStyle());
            }
            if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::DEFAULT_MAP)) {
                RenderDefaultMapPage(renderer, item_font, kMapWidth, kMapHeight, GetMapStatus());
            } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI)) {
                RenderWalkingRoutePlanPage(renderer, item_font, kMapWidth, kMapHeight, GetMapStatus(), "步行导航路书");
            }  else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::DRAW_MARKER)) {
                RenderDrawMarkerPage(renderer, item_font, kMapWidth, kMapHeight, GetMapStatus());
            } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::MULTI_MAP)) {
                RenderMultiMapPage(renderer, item_font, kMapWidth, kMapHeight, GetMapStatus());
            }
            if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH)) {
                route_search_snapshot = GetRouteSearchSnapshot();
                SDL_Rect search_viewport{kSearchPanelX, 0, kSearchPanelWidth, kMapHeight};
                SDL_RenderSetViewport(renderer, &search_viewport);
                RenderRouteSearchPage(renderer, item_font, kSearchPanelWidth, kMapHeight,
                                      route_search_snapshot, route_search_ui_state);
                SDL_RenderSetViewport(renderer, nullptr);
            } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::POI_SEARCH)) {
                poi_search_snapshot = GetPoiSearchSnapshot();
                SDL_Rect search_viewport{kSearchPanelX, 0, kSearchPanelWidth, kMapHeight};
                SDL_RenderSetViewport(renderer, &search_viewport);
                RenderPoiSearchPage(renderer, item_font, kSearchPanelWidth, kMapHeight,
                                    poi_search_snapshot, poi_search_ui_state);
                SDL_RenderSetViewport(renderer, nullptr);
            } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH)) {
                geocode_search_snapshot = GetGeocodeSearchSnapshot();
                SDL_Rect search_viewport{kSearchPanelX, 0, kSearchPanelWidth, kMapHeight};
                SDL_RenderSetViewport(renderer, &search_viewport);
                RenderGeocodeSearchPage(renderer, item_font, kSearchPanelWidth, kMapHeight,
                                       geocode_search_snapshot, geocode_search_ui_state);
                SDL_RenderSetViewport(renderer, nullptr);
            }
            DrawSidePanel(renderer, title_font, item_font, demos, ui);
            if (IsBottomPanelDemo()) {
                DrawBottomPanel(renderer, title_font, item_font, GetMapZoomLevel(), GetMapRotationAngle(),
                                coord_input_text, coord_text_input_active, zoom_input_text, zoom_text_input_active,
                                rotate_input_text, rotate_text_input_active, map_style_selected, style_path_text,
                                style_path_input_active, mouse_x, mouse_y, navi_interval_input_text,
                                navi_interval_text_input_active, show_scale_control);
            }
            FillRendererMargins(renderer, GetCurrentLayoutWidth(), GetCurrentLayoutHeight());
#ifndef _WIN32
            CapturePendingMapScreenshotCommand(renderer);
#endif
            SDL_RenderPresent(renderer);
#ifndef _WIN32
            CompleteCapturedMapScreenshotCommand();
#endif
            ui_dirty = false;
            ui_waiting_render = false;
        } else if (ui_dirty) {
            // SDL 双缓冲下，单独 present UI 可能导致左侧地图 backbuffer 内容异常；
            // 统一请求一帧地图重绘后再合成右侧 UI。
            if (!ui_waiting_render) {
                ui_waiting_render = PostMapRenderEvent();
            }
        }
        if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH)) {
            route_search_snapshot = GetRouteSearchSnapshot();
        } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::POI_SEARCH)) {
            poi_search_snapshot = GetPoiSearchSnapshot();
        } else if (GetActiveDemoId() == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH)) {
            geocode_search_snapshot = GetGeocodeSearchSnapshot();
        }
        SDL_Delay(16);
    }

#ifndef _WIN32
    StopMapCommandServer();
#endif
    ShutdownMultiMapDemo();
    ShutdownMapAppRuntime();
    SDL_Delay(50);
    if (title_font) {
        TTF_CloseFont(title_font);
    }
    if (item_font) {
        TTF_CloseFont(item_font);
    }
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
