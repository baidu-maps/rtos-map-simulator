#include "demo/multi_map_page.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <cstdio>
#include <string>
#include <chrono>

#if ENABLE_MAPSDK
#include "auth/auth_license_api.h"
#include "base/base_api.h"
#include "view/map_view_api.h"
#include "MapCanvasImpl.h"
#include "freertos_app.h"
#include <memory>
#include <array>

using namespace baidu::rtos_map::view;

namespace {
struct SubMap {
    MapViewHandle handle{kInvalidMapViewHandle};
    std::shared_ptr<MapCanvasImpl> canvas;
    int x{0};
    int y{0};
    int w{0};
    int h{0};
};

struct MultiMapState {
    std::array<SubMap, 4> maps;
    bool initialized{false};
    int activeIdx{-1};  // sub-map captured on TouchDown
};

MultiMapState g_state;

// City centers: Beijing, Shanghai, Guangzhou, Shenzhen
constexpr double kCities[4][2] = {
    {116.4074, 39.9042},
    {121.4737, 31.2304},
    {113.2644, 23.1291},
    {114.0579, 22.5431},
};
constexpr const char* kCityNames[4] = {"Beijing", "Shanghai", "Guangzhou", "Shenzhen"};

static TouchEvent MakeTouchEvent(TouchEvent::Type type, float x, float y) {
    Touch t{};
    t.identifier = 0;
    t.screenX = t.pageX = t.clientX = x;
    t.screenY = t.pageY = t.clientY = y;
    t.timeStamp = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    TouchEvent ev{};
    ev.type = type;
    ev.touches.push_back(t);
    if (type == TouchEvent::Type::TOUCH_MOVE) {
        ev.touches.push_back(t);
    }
    ev.changedTouches.push_back(t);
    ev.targetTouches.push_back(t);
    return ev;
}

// Returns the sub-map index whose viewport contains (x,y), or -1.
static int HitTestSubMap(float x, float y) {
    if (!g_state.initialized) return -1;
    for (int i = 0; i < 4; ++i) {
        const SubMap& m = g_state.maps[i];
        if (x >= m.x && x < m.x + m.w && y >= m.y && y < m.y + m.h)
            return i;
    }
    return -1;
}
} // namespace

void InitMultiMapDemo(SDL_Renderer* renderer, int totalW, int totalH) {
    if (g_state.initialized) return;

    int hw = totalW / 2;
    int hh = totalH / 2;
    int offsets[4][2] = {{0, 0}, {hw, 0}, {0, hh}, {hw, hh}};

    std::fprintf(stderr, "[MultiMap] InitMultiMapDemo totalW=%d totalH=%d quadrant=%dx%d\n",
                 totalW, totalH, hw, hh);

    for (int i = 0; i < 4; ++i) {
        SubMap& m = g_state.maps[i];
        m.x = offsets[i][0];
        m.y = offsets[i][1];
        m.w = hw;
        m.h = hh;

        m.handle = MapViewApi::Create();
        std::fprintf(stderr, "[MultiMap] map[%d] handle=%d offset=(%d,%d) size=(%dx%d)\n",
                     i, m.handle, m.x, m.y, m.w, m.h);

        m.canvas = std::make_shared<MapCanvasImpl>();
        m.canvas->setCanvas(renderer);

        MapViewApi::SetCanvas(m.handle, m.canvas);
        MapViewApi::SetSize(m.handle, m.w, m.h);
        MapViewApi::SetUIThreadFunc(m.handle, []() { PostMapRenderEvent(); });
        MapViewApi::InitMap(m.handle);
        MapViewApi::setCenterPoint(m.handle, {kCities[i][0], kCities[i][1]});
        MapViewApi::setZoom(m.handle, 12.0f);
        std::fprintf(stderr, "[MultiMap] map[%d] %s init done lng=%.4f lat=%.4f\n",
                     i, kCityNames[i], kCities[i][0], kCities[i][1]);
    }
    g_state.initialized = true;
    std::fprintf(stderr, "[MultiMap] InitMultiMapDemo done\n");
}

void ShutdownMultiMapDemo() {
    if (!g_state.initialized) return;
    for (auto& m : g_state.maps) {
        if (m.handle != kInvalidMapViewHandle) {
            MapViewApi::Destroy(m.handle);
            m.handle = kInvalidMapViewHandle;
        }
        m.canvas.reset();
    }
    g_state.initialized = false;
}

static void DrawSimpleText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color) {
    if (!renderer || !font || text.empty()) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) { SDL_FreeSurface(surf); return; }
    SDL_Rect dst{x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}
#endif // ENABLE_MAPSDK

void RenderMultiMapPage(SDL_Renderer* renderer, TTF_Font* font, int width, int height, const std::string& status) {
    if (!renderer) return;
#if ENABLE_MAPSDK
    if (!g_state.initialized) {
        InitMultiMapDemo(renderer, width, height);
    }

    // Render each sub-map into its viewport quadrant
    static int render_cnt = 0;
    ++render_cnt;
    if (render_cnt <= 3) {
        std::fprintf(stderr, "[MultiMap] RenderMultiMapPage frame=%d\n", render_cnt);
    }
    for (int i = 0; i < 4; ++i) {
        auto& m = g_state.maps[i];
        if (m.handle == kInvalidMapViewHandle) continue;
        SDL_Rect vp{m.x, m.y, m.w, m.h};
        SDL_RenderSetViewport(renderer, &vp);
        SDL_RenderSetClipRect(renderer, nullptr);
        if (render_cnt <= 3) {
            std::fprintf(stderr, "[MultiMap] RequestRender map[%d] handle=%d vp=(%d,%d,%d,%d)\n",
                         i, m.handle, vp.x, vp.y, vp.w, vp.h);
        }
        MapViewApi::RequestRender(m.handle);
        DrawSimpleText(renderer, font, kCityNames[i], 6, 6, SDL_Color{255, 255, 255, 220});
    }
    SDL_RenderSetViewport(renderer, nullptr);
    SDL_RenderSetClipRect(renderer, nullptr);

    // Draw grid dividers
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawLine(renderer, width / 2, 0, width / 2, height);
    SDL_RenderDrawLine(renderer, 0, height / 2, width, height / 2);
    (void)status;
#else
    SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
    SDL_Rect bg{0, 0, width, height};
    SDL_RenderFillRect(renderer, &bg);
    if (font) {
        SDL_Surface* surf = TTF_RenderUTF8_Blended(font, "MultiMap (MAPSDK disabled)", SDL_Color{200, 200, 200, 255});
        if (surf) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (tex) {
                SDL_Rect dst{16, height / 2 - 10, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, nullptr, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surf);
        }
    }
    (void)status;
#endif
}

bool MultiMapTouchDown(float x, float y) {
#if ENABLE_MAPSDK
    int idx = HitTestSubMap(x, y);
    if (idx < 0) return false;
    g_state.activeIdx = idx;
    const SubMap& m = g_state.maps[idx];
    auto ev = MakeTouchEvent(TouchEvent::Type::TOUCH_START, x - m.x, y - m.y);
    std::fprintf(stderr, "[MultiMap] TouchDown map[%d] local=(%.0f,%.0f)\n", idx, x - m.x, y - m.y);
    return MapViewApi::OnTouchDown(m.handle, ev);
#else
    (void)x; (void)y; return false;
#endif
}

bool MultiMapTouchMove(float x, float y) {
#if ENABLE_MAPSDK
    int idx = g_state.activeIdx >= 0 ? g_state.activeIdx : HitTestSubMap(x, y);
    if (idx < 0) return false;
    const SubMap& m = g_state.maps[idx];
    auto ev = MakeTouchEvent(TouchEvent::Type::TOUCH_MOVE, x - m.x, y - m.y);
    return MapViewApi::OnTouchMove(m.handle, ev);
#else
    (void)x; (void)y; return false;
#endif
}

bool MultiMapTouchUp(float x, float y) {
#if ENABLE_MAPSDK
    int idx = g_state.activeIdx >= 0 ? g_state.activeIdx : HitTestSubMap(x, y);
    g_state.activeIdx = -1;
    if (idx < 0) return false;
    const SubMap& m = g_state.maps[idx];
    auto ev = MakeTouchEvent(TouchEvent::Type::TOUCH_END, x - m.x, y - m.y);
    std::fprintf(stderr, "[MultiMap] TouchUp map[%d] local=(%.0f,%.0f)\n", idx, x - m.x, y - m.y);
    return MapViewApi::OnTouchUp(m.handle, ev);
#else
    (void)x; (void)y; return false;
#endif
}
