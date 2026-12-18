#include "route_navi_demo.h"

#if ENABLE_MAPSDK
#if ENABLE_LAMP
#include "lamp/traffic_light_type.h"
#endif
#include "navi_api.h"
#include "freertos_app.h"
#include "utils.h"
#include "v_config.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace {
namespace navi = baidu::rtos_map::navi;
using baidu::rtos_map::navi::location::Location;

constexpr int kPlaybackIntervalMs = 400;
constexpr double kPlaybackStepM = 6.0;
constexpr double kPlaybackSpeedMs = kPlaybackStepM * 1000.0 / kPlaybackIntervalMs;   // 15 m/s

std::atomic<int> g_generation{0};               // 每次 Stop / Prepare 递增，作废在途回放
std::atomic<bool> g_paused{false};
// 以下只在主线程读写
RouteNaviPhase g_phase = RouteNaviPhase::IDLE;
RouteNaviKind g_kind = RouteNaviKind::MOTORCYCLE;
navi::NavViewMode g_view_mode = navi::NavViewMode::OVERVIEW;
int g_last_step = -1;

uint64_t NowMs() {
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}

double ApproxMeters(double lng1, double lat1, double lng2, double lat2) {
    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
    double x = (lng2 - lng1) * kDegToRad * std::cos((lat1 + lat2) * 0.5 * kDegToRad);
    double y = (lat2 - lat1) * kDegToRad;
    return 6371000.0 * std::sqrt(x * x + y * y);
}

double ApproxBearingDeg(double lng1, double lat1, double lng2, double lat2) {
    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
    double x = (lng2 - lng1) * kDegToRad * std::cos((lat1 + lat2) * 0.5 * kDegToRad);
    double y = (lat2 - lat1) * kDegToRad;
    double deg = std::atan2(x, y) / kDegToRad;
    return deg < 0.0 ? deg + 360.0 : deg;
}

// 路线文件 step 的 dir 不是行驶方位，回放改用相邻点之间的方位角
void FillTravelDirections(std::vector<NaviPoint>* points) {
    for (size_t i = 0; i < points->size(); ++i) {
        NaviPoint& p = (*points)[i];
        size_t j = i + 1;
        while (j < points->size() && ApproxMeters(p.lng, p.lat, (*points)[j].lng, (*points)[j].lat) < 1.0) {
            ++j;
        }
        if (j < points->size()) {
            p.dir = ApproxBearingDeg(p.lng, p.lat, (*points)[j].lng, (*points)[j].lat);
        } else if (i > 0) {
            p.dir = (*points)[i - 1].dir;
        }
    }
}

const char* KindName(RouteNaviKind kind) {
    switch (kind) {
        case RouteNaviKind::WALKING: return "walking";
        case RouteNaviKind::RIDING: return "riding";
        default: return "motorcycle";
    }
}

const char* ViewModeName(navi::NavViewMode mode) {
    switch (mode) {
        case navi::NavViewMode::NORMAL: return "NORMAL";
        case navi::NavViewMode::FOLLOW: return "FOLLOW";
        case navi::NavViewMode::FREE: return "FREE";
        default: return "OVERVIEW";
    }
}

#if ENABLE_LAMP
using namespace baidu::rtos_map::lamp;

const char* ColorName(LampColor color) {
    switch (color) {
        case LampColor::OFF: return "off";
        case LampColor::RED: return "red";
        case LampColor::YELLOW: return "yellow";
        case LampColor::GREEN: return "green";
        case LampColor::YELLOW_FLASH: return "flash";
        default: return "unknown";
    }
}

// 格式由 test/lamp/tools/lamp_log_tool.py 的 --check-countdown 解析，改动时同步修改脚本
void PrintLights(const std::vector<NextTrafficLight>& lights) {
    unsigned long long tick = NowMs() / 1000;
    if (lights.empty()) {
        fprintf(stderr, "[LampCountdown] tick=%llu lights=0\n", tick);
        return;
    }
    const auto& s = lights.front();
    fprintf(stderr, "[LampCountdown] tick=%llu flow=%d dist=%d color=%s remain=%d\n",
            tick, s.flowDirection, s.distance, ColorName(s.color), s.remainSeconds);
}
#endif

void PostLocation(int generation, const NaviPoint& point, double speed) {
    EnqueueMainThreadMapWork([generation, point, speed]() {
        if (g_generation.load() != generation) {
            return;
        }
        Location loc(point.lat, point.lng, NowMs(), point.dir, -1.0, 10.0, speed);
        // 车标朝向取罗盘（弧度），不喂时停在正北；回放没有罗盘，用行驶方向代替
        navi::NaviApi::GetInstance()->UpdateCompass(static_cast<float>(point.dir * M_PI / 180.0));
        navi::NaviApi::GetInstance()->UpdateLocation(loc);
    });
}

void PlayRoute(int generation) {
    std::vector<NaviPoint> points = navi_simulation_data({std::string(MAP_ROUTES_DATA_1)}, kPlaybackStepM);
    FillTravelDirections(&points);
    fprintf(stderr, "[LampCountdown] playback points=%zu\n", points.size());
    for (size_t i = 0; i < points.size(); ++i) {
        while (g_paused.load()) {
            if (g_generation.load() != generation) {
                return;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (g_generation.load() != generation) {
            return;
        }
        PostLocation(generation, points[i], kPlaybackSpeedMs);
        std::this_thread::sleep_for(std::chrono::milliseconds(kPlaybackIntervalMs));
    }
    EnqueueMainThreadMapWork([generation]() {
        if (g_generation.load() != generation) {
            return;
        }
        g_phase = RouteNaviPhase::FINISHED;
        g_paused.store(false);
        fprintf(stderr, "[LampCountdown] playback finished\n");
    });
}

void SetViewMode(navi::NavViewMode mode) {
    g_view_mode = mode;
    navi::NaviApi::GetInstance()->setNaviViewMode(mode);
    fprintf(stderr, "[LampCountdown] view mode=%s tick=%llu\n", ViewModeName(mode),
            static_cast<unsigned long long>(NowMs() / 1000));
}

#if ENABLE_LAMP
using navi::CruiseErrorCode;
using navi::CruiseState;

std::atomic<int> g_cruise_generation{0};    // 每次开始 / 停止巡航递增，作废在途回放
CruiseState g_cruise_state = CruiseState::IDLE;     // 只在主线程读写

const char* CruiseStateName(CruiseState state) {
    switch (state) {
        case CruiseState::CONNECTING: return "CONNECTING";
        case CruiseState::RUNNING: return "RUNNING";
        case CruiseState::RECONNECTING: return "RECONNECTING";
        case CruiseState::FAILED: return "FAILED";
        default: return "IDLE";
    }
}

// 循环回放；回到起点时位置会跳变，演示可以接受
void PlayCruise(int generation) {
    std::vector<NaviPoint> points = navi_simulation_data({std::string(MAP_ROUTES_DATA_1)}, kPlaybackStepM);
    FillTravelDirections(&points);
    fprintf(stderr, "[Cruise] playback points=%zu\n", points.size());
    while (g_cruise_generation.load() == generation && !points.empty()) {
        for (size_t i = 0; i < points.size() && g_cruise_generation.load() == generation; ++i) {
            NaviPoint p = points[i];
            EnqueueMainThreadMapWork([generation, p]() {
                if (g_cruise_generation.load() != generation) {
                    return;
                }
                Location loc(p.lat, p.lng, NowMs(), p.dir, -1.0, 10.0, kPlaybackSpeedMs);
                navi::NaviApi::GetInstance()->UpdateCompass(static_cast<float>(p.dir * M_PI / 180.0));
                navi::NaviApi::GetInstance()->UpdateLocation(loc);
            });
            std::this_thread::sleep_for(std::chrono::milliseconds(kPlaybackIntervalMs));
        }
    }
}

void StopCruise() {
    ++g_cruise_generation;
    if (navi::NaviApi::GetInstance()->StopCruise()) {
        fprintf(stderr, "[Cruise] stopped tick=%llu\n", static_cast<unsigned long long>(NowMs() / 1000));
    }
    g_cruise_state = CruiseState::IDLE;
}
#endif
} // namespace

void PrepareRouteNaviDemo(RouteNaviKind kind) {
    StopRouteNaviDemo();
    g_kind = kind;
    g_phase = RouteNaviPhase::READY;
    g_view_mode = navi::NavViewMode::OVERVIEW;     // InitNaviView 后默认全览
    g_last_step = -1;
    navi::NaviApi::GetInstance()->RegisterTrackCallback([](navi::NaviType, int step, const std::string&,
                                                           const std::string&, const std::string&) {
        if (step != g_last_step) {
            g_last_step = step;
            fprintf(stderr, "[LampCountdown] navi step=%d tick=%llu\n", step,
                    static_cast<unsigned long long>(NowMs() / 1000));
        }
    });
#if ENABLE_LAMP
    auto* api = navi::NaviApi::GetInstance();
    api->RegisterTrafficLightCallback(PrintLights);
    bool view_ok = api->InitLampView(GetActiveMapHandle(), LampViewOption());
    bool cruise = api->StartCruise();       // 互斥检查：已加载路线时应返回 false
    fprintf(stderr, "[LampCountdown] prepare kind=%s lamp view=%d cruise while navi=%d (expect 0)\n", KindName(kind),
            view_ok ? 1 : 0, cruise ? 1 : 0);
#else
    fprintf(stderr, "[LampCountdown] prepare kind=%s (lamp disabled)\n", KindName(kind));
#endif
}

void StartRouteNaviDemo() {
    if (g_phase != RouteNaviPhase::READY) {
        return;
    }
    auto* navi_api = navi::NaviApi::GetInstance();
    navi::NaviType navi_type = navi::NaviType::BIKING;
    if (g_kind == RouteNaviKind::WALKING) {
        navi_type = navi::NaviType::WALKING;
    } else if (g_kind == RouteNaviKind::MOTORCYCLE) {
        navi_type = navi::NaviType::MOTOBIKE;
    }
    navi_api->SetNaviType(navi_type);
    SetViewMode(navi::NavViewMode::FOLLOW);
    bool navi_started = navi_api->StartNavi();
    fprintf(stderr, "[LampCountdown] start kind=%s navi=%d\n", KindName(g_kind), navi_started ? 1 : 0);
    g_phase = RouteNaviPhase::RUNNING;
    g_paused.store(false);
    std::thread(PlayRoute, g_generation.load()).detach();
}

void ToggleRouteNaviDemoPause() {
    if (g_phase != RouteNaviPhase::RUNNING) {
        return;
    }
    bool paused = !g_paused.load();
    g_paused.store(paused);
    fprintf(stderr, "[LampCountdown] %s tick=%llu\n", paused ? "pause" : "resume",
            static_cast<unsigned long long>(NowMs() / 1000));
}

void CycleRouteNaviDemoViewMode() {
    if (g_phase == RouteNaviPhase::CRUISE) {
        // 巡航没有路线，OVERVIEW 无效：只在 NORMAL / FOLLOW 间切换
        SetViewMode(g_view_mode == navi::NavViewMode::FOLLOW ? navi::NavViewMode::NORMAL : navi::NavViewMode::FOLLOW);
        return;
    }
    // READY 时还没有车位置，NORMAL / FOLLOW 会把地图中心设到 (0, 0)，所以只在开始导航后可切
    if (g_phase != RouteNaviPhase::RUNNING && g_phase != RouteNaviPhase::FINISHED) {
        return;
    }
    switch (g_view_mode) {
        case navi::NavViewMode::NORMAL: SetViewMode(navi::NavViewMode::FOLLOW); break;
        case navi::NavViewMode::FOLLOW: SetViewMode(navi::NavViewMode::OVERVIEW); break;
        default: SetViewMode(navi::NavViewMode::NORMAL); break;
    }
}

void ToggleRouteCruiseDemo() {
#if ENABLE_LAMP
    if (g_phase == RouteNaviPhase::CRUISE) {
        StopRouteNaviDemo();
        return;
    }
    StopRouteNaviDemo();        // 与导航互斥：先退出导航（移除导航与红绿灯图层）
    auto* api = navi::NaviApi::GetInstance();
    api->RegisterCruiseStateCallback([](CruiseState s, CruiseErrorCode code, const std::string& message) {
        g_cruise_state = s;
        fprintf(stderr, "[Cruise] state=%s code=%d message=%s tick=%llu\n", CruiseStateName(s),
                static_cast<int>(code), message.c_str(), static_cast<unsigned long long>(NowMs() / 1000));
        if (s == CruiseState::RUNNING) {
            // 互斥检查：巡航期间加载导航路线应返回 false
            bool init = navi::NaviApi::GetInstance()->Init(std::string(MAP_ROUTES_DATA_1), [](bool) {});
            fprintf(stderr, "[Cruise] navi init while cruising=%d (expect 0)\n", init ? 1 : 0);
        }
    });
    // 巡航只画灯、不触发灯态回调；导航灯态日志为 flow/dist/color/remain
    api->RegisterTrafficLightCallback(PrintLights);
    bool started = api->StartCruise();
    navi::NaviOverlayHandles overlays;
    bool navi_view = started && api->InitNaviView(GetActiveMapHandle(), overlays);    // 车标，默认 FOLLOW
    bool view_ok = started && api->InitLampView(GetActiveMapHandle(), LampViewOption());
    fprintf(stderr, "[Cruise] start=%d navi view=%d lamp view=%d\n", started ? 1 : 0, navi_view ? 1 : 0,
            view_ok ? 1 : 0);
    if (!started) {
        return;
    }
    g_phase = RouteNaviPhase::CRUISE;
    g_view_mode = navi::NavViewMode::FOLLOW;    // 巡航 InitNaviView 默认跟随
#if !ENABLE_WEBSOCKET
    g_cruise_state = CruiseState::RUNNING;      // webapi 巡航没有状态回调
#endif
    std::thread(PlayCruise, ++g_cruise_generation).detach();
#endif
}

void StopRouteNaviDemo() {
#if ENABLE_LAMP
    StopCruise();
#endif
    ++g_generation;
    g_paused.store(false);
    if (g_phase == RouteNaviPhase::IDLE) {
        return;
    }
    bool navi_loaded = g_phase != RouteNaviPhase::CRUISE;
    g_phase = RouteNaviPhase::IDLE;
    if (navi_loaded) {
        navi::NaviApi::GetInstance()->ExitNavi();   // 同时移除红绿灯图层、清空灯态
    }
    fprintf(stderr, "[LampCountdown] demo stopped\n");
}

RouteNaviDemoState GetRouteNaviDemoState() {
    RouteNaviDemoState state;
    state.phase = g_phase;
    state.paused = g_paused.load();
    state.viewMode = ViewModeName(g_view_mode);
#if ENABLE_LAMP
    state.cruiseSupported = true;
    state.cruiseState = CruiseStateName(g_cruise_state);
#endif
    return state;
}
#else
void PrepareRouteNaviDemo(RouteNaviKind) {}
void StartRouteNaviDemo() {}
void ToggleRouteNaviDemoPause() {}
void CycleRouteNaviDemoViewMode() {}
void ToggleRouteCruiseDemo() {}
void StopRouteNaviDemo() {}
RouteNaviDemoState GetRouteNaviDemoState() {
    return RouteNaviDemoState();
}
#endif
