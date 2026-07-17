#include "map_runtime.h"
#include "app_config.h"

#if ENABLE_MAPSDK
#include "auth_license_api.h"
#include "base_api.h"
#include "map_component_api.h"
#include "route_tile_runtime.h"
#include "v_config.h"
#include "freertos_app.h"
#include "search/common/search_error_code.h"
#include "search/search_api.h"
#include "navi_api.h"
#include "MapCanvasImpl.h"
#include "map/view_touch_define.h"
#include "map/view_rotation_define.h"
#include "utils.h"
#include <memory>
#endif

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

namespace baidu::rtos_map::base::app {
std::string getAppCachePath();
std::string getResPath();
}

bool PostMapRenderEvent();
void RequestRenderOnMainThreadSync();

namespace {
std::thread::id g_map_main_thread_id;
std::atomic<bool> g_map_main_thread_set{false};
} // namespace

#if ENABLE_MAPSDK
namespace {
baidu::rtos_map::view::TouchEvent MakeSingleTouchEvent(
    baidu::rtos_map::view::TouchEvent::Type type, float x, float y) {
    using namespace baidu::rtos_map::view;
    Touch touch{};
    touch.identifier = 0;
    touch.screenX = x;
    touch.screenY = y;
    touch.pageX = x;
    touch.pageY = y;
    touch.clientX = x;
    touch.clientY = y;
    touch.timeStamp = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch())
            .count());

    TouchEvent event{};
    event.type = type;
    event.touches.push_back(touch);
    // 兼容 SDK 当前 BMap::OnTouchMove 读取 event.touches[1] 的实现。
    if (type == TouchEvent::Type::TOUCH_MOVE) {
        event.touches.push_back(touch);
    }
    event.changedTouches.push_back(touch);
    event.targetTouches.push_back(touch);
    return event;
}

RotateEvent MakeRotateEvent(
    RotateEvent::Type type, float rotateDegree, bool direction) {
    RotateEvent event{};
    event.type = type;
    event.rotateDegree = rotateDegree;
    event.direction = direction;
    event.velocity = 0.0f;
    event.duration = 0.0f;
    event.timeStamp = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch())
            .count());
    return event;
}
} // namespace
#endif

void MarkMapMainThread() {
    g_map_main_thread_id = std::this_thread::get_id();
    g_map_main_thread_set.store(true);
}

bool MapRuntime::Init(int width, int height) {
    map_width_ = width;
    map_height_ = height;
#if ENABLE_MAPSDK
    using namespace baidu::rtos_map;
    using namespace baidu::rtos_map::auth;
    using namespace baidu::rtos_map::base;
    using namespace baidu::rtos_map::license;
    using namespace baidu::rtos_map::view;

    ready_ = false;
    SetStatus("requesting license");
    struct AuthSyncState {
        std::mutex mtx;
        std::condition_variable cv;
        bool done{false};
        bool abandoned{false};
    };
    auto auth_sync = std::make_shared<AuthSyncState>();
    BaseApi::GetInstance()->SetPackageName(MAPSDK_PACKAGE_NAME);
    AuthLicenseApi* auth = AuthLicenseApi::GetInstance();
    auth->SetAk(MAPSDK_AK);
    auth->RequestLicense([this, auth, width, height, auth_sync](LicenseErrorCode licenseCode) {
        if (static_cast<int>(licenseCode) != 0) {
            ready_ = false;
            SetStatus("license request failed: " + std::to_string(static_cast<int>(licenseCode)));
            {
                std::lock_guard<std::mutex> lk(auth_sync->mtx);
                auth_sync->done = true;
            }
            auth_sync->cv.notify_all();
            return;
        }

        SetStatus("authenticating");
        auth->Authenticate([this, width, height, auth_sync](MapAuthErrorCode authCode) {
            {
                std::lock_guard<std::mutex> lk(auth_sync->mtx);
                if (auth_sync->abandoned) {
                    return;
                }
            }
            if (static_cast<int>(authCode) != 0) {
                ready_ = false;
                SetStatus("mapsdk auth failed: " + std::to_string(static_cast<int>(authCode)));
                std::fprintf(stderr, "[MapRuntime][auth] authCode = %d\n", static_cast<int>(authCode));
            } else {
                MapComponentApi& mapApi = MapComponentApi::GetInstance();
                mapApi.MarkComponentAlive(true);
                auto canvas = std::make_shared<MapCanvasImpl>();
                canvas->setCanvas(canvas_context_);
                canvas->setCanvasSize(width, height);
                mapApi.SetCanvas(canvas);
                mapApi.SetSize(width, height);
                mapApi.SetUIThreadFunc([]() {
                    PostMapRenderEvent();
                });
                mapApi.InitMap();
                PostMapRenderEvent();
                ready_ = true;
                SetStatus("mapsdk initialized after license+auth");
            }
            {
                std::lock_guard<std::mutex> lk(auth_sync->mtx);
                auth_sync->done = true;
            }
            auth_sync->cv.notify_all();
        });
    });
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(8);
    std::unique_lock<std::mutex> lk(auth_sync->mtx);
    while (!auth_sync->done && std::chrono::steady_clock::now() < deadline) {
        lk.unlock();
        // HTTP 鉴权回调经 EnqueueMainThreadMapWork 投递到主线程；阻塞等待时必须泵送事件。
        ProcessMapRenderEvent();
        lk.lock();
        auth_sync->cv.wait_for(lk, std::chrono::milliseconds(10), [&auth_sync]() {
            return auth_sync->done;
        });
    }
    if (!auth_sync->done) {
        auth_sync->abandoned = true;
        ready_ = false;
        SetStatus("mapsdk auth/license timeout");
        return false;
    }

#else
    (void)width;
    (void)height;
    ready_ = true;
    SetStatus("mapsdk disabled, using placeholder");
#endif
    return ready_;
}

void MapRuntime::RequestRender() {
#if ENABLE_MAPSDK
    if (ready_) {
        // 强制保证 RequestRender 只在“地图主线程”执行，避免 uiThreadFunc 由非主线程触发导致闪烁
        if (g_map_main_thread_set.load() && std::this_thread::get_id() != g_map_main_thread_id) {
            (void)PostMapRenderEvent();
            return;
        }
        baidu::rtos_map::view::MapComponentApi::GetInstance().RequestRender();
    }
#endif
}

bool MapRuntime::OnTouchDown(float x, float y) {
#if ENABLE_MAPSDK
    if (!ready_) {
        return false;
    }
    auto event = MakeSingleTouchEvent(baidu::rtos_map::view::TouchEvent::Type::TOUCH_START, x, y);
    return baidu::rtos_map::view::MapComponentApi::GetInstance().OnTouchDown(event);
#else
    (void)x;
    (void)y;
    return false;
#endif
}

bool MapRuntime::OnTouchMove(float x, float y) {
#if ENABLE_MAPSDK
    if (!ready_) {
        return false;
    }
    auto event = MakeSingleTouchEvent(baidu::rtos_map::view::TouchEvent::Type::TOUCH_MOVE, x, y);
    return baidu::rtos_map::view::MapComponentApi::GetInstance().OnTouchMove(event);
#else
    (void)x;
    (void)y;
    return false;
#endif
}

bool MapRuntime::OnTouchUp(float x, float y) {
#if ENABLE_MAPSDK
    if (!ready_) {
        return false;
    }
    auto event = MakeSingleTouchEvent(baidu::rtos_map::view::TouchEvent::Type::TOUCH_END, x, y);
    return baidu::rtos_map::view::MapComponentApi::GetInstance().OnTouchUp(event);
#else
    (void)x;
    (void)y;
    return false;
#endif
}

bool MapRuntime::OnRotationStart(float rotateDegree, bool direction) {
#if ENABLE_MAPSDK
    if (!ready_) {
        return false;
    }
    auto event = MakeRotateEvent(RotateEvent::Type::ROTATE_START, rotateDegree, direction);
    return baidu::rtos_map::view::MapComponentApi::GetInstance().OnRotationStart(event);
#else
    (void)rotateDegree;
    (void)direction;
    return false;
#endif
}

bool MapRuntime::OnRotation(float rotateDegree, bool direction) {
#if ENABLE_MAPSDK
    if (!ready_) {
        return false;
    }
    auto event = MakeRotateEvent(RotateEvent::Type::ROTATE_MOVE, rotateDegree, direction);
    return baidu::rtos_map::view::MapComponentApi::GetInstance().OnRotation(event);
#else
    (void)rotateDegree;
    (void)direction;
    return false;
#endif
}

bool MapRuntime::OnRotationEnd(float rotateDegree, bool direction) {
#if ENABLE_MAPSDK
    if (!ready_) {
        return false;
    }
    auto event = MakeRotateEvent(RotateEvent::Type::ROTATE_END, rotateDegree, direction);
    return baidu::rtos_map::view::MapComponentApi::GetInstance().OnRotationEnd(event);
#else
    (void)rotateDegree;
    (void)direction;
    return false;
#endif
}

bool MapRuntime::RunDemo(MapRuntime::DemoId demo_id) {
#if ENABLE_MAPSDK
    active_demo_task_id_.fetch_add(1);
    walking_route_navi_paused_.store(false);
    {
        std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
        walking_route_navi_state_ = WalkingRouteNaviState{};
    }
    if (demo_id == DemoId::ROUTE_TILE_DOWNLOAD) {
        return RunDemoRouteTileDownload();
    }
    if (demo_id == DemoId::OFFLINE_DOWNLOAD) {
        SetStatus("demo ok: offline download");
        return true;
    }
    if (demo_id == DemoId::REVERSE_GEOCODE) {
        SetStatus("demo ok: reverse geocode");
        return true;
    }
    if (demo_id == DemoId::DEFAULT_MAP) {
        return RunDemoDefaultMap();
    }
    if (demo_id == DemoId::GEOJSON_PATH_OVERVIEW) {
        return RunDemoGeoJsonPathOverview();
    }
    if (demo_id == DemoId::WALKING_ROUTE_PLAN) {
        return RunDemoWalkingRoutePlan();
    }
    if (demo_id == DemoId::WALKING_ROUTE_NAVI_PREVIEW) {
        return RunDemoWalkingRouteNaviPreview();
    }
    if (demo_id == DemoId::WALKING_ROUTE_NAVI) {
        return RunDemoWalkingRouteNavi();
    }
    if (demo_id == DemoId::DRAW_MARKER) {
        return RunDemoDrawMarker();
    }
    if (demo_id == DemoId::ROUTE_SEARCH) {
        SetStatus("demo ok: route search");
        return true;
    }
    if (demo_id == DemoId::POI_SEARCH) {
        SetStatus("demo ok: poi search");
        return true;
    }
    SetStatus("demo rejected: unknown demo id");
    return false;
#else
    (void)demo_id;
    SetStatus("demo rejected: mapsdk disabled");
    return false;
#endif
}

#if ENABLE_MAPSDK
bool MapRuntime::EnsureMapReinitialized() {
    using namespace baidu::rtos_map::view;
    (void)baidu::rtos_map::navi::NaviApi::GetInstance()->ExitNavi();
    if (ready_) {
        MapComponentApi::GetInstance().MarkComponentAlive(false);
        ready_ = false;
    }
    demo_layer_id_ = -1;
    demo_polyline_overlay_id_ = -1;
    demo_marker_overlay_id_ = -1;
    return Init(map_width_, map_height_);
}

bool MapRuntime::EnsureDemoOverlayLayerAndPolyline() {
    using namespace baidu::rtos_map::view;
    MapComponentApi& mapApi = MapComponentApi::GetInstance();
    if (demo_layer_id_ < 0) {
        demo_layer_id_ = mapApi.createLayer(LayerType::OVERLAYER, "DemoOverlayLayer");
    }
    if (demo_layer_id_ < 0) {
        return false;
    }
    if (demo_polyline_overlay_id_ < 0) {
        demo_polyline_overlay_id_ = mapApi.CreatePolyline();
    }
    return demo_polyline_overlay_id_ >= 0;
}

bool MapRuntime::ApplyGeoJsonRouteFromFile(const std::string& geojson_abs_path) {
    if (!ready_) {
        return false;
    }
    if (!EnsureDemoOverlayLayerAndPolyline()) {
        return false;
    }
    using namespace baidu::rtos_map::view;
    MapComponentApi& mapApi = MapComponentApi::GetInstance();
    mapApi.setPolylinePointsURI(demo_polyline_overlay_id_, geojson_abs_path);
    mapApi.setPolylineLineWidth(demo_polyline_overlay_id_, 12);
    mapApi.setPolylineFillColor(demo_polyline_overlay_id_, baidu::rtos_map::VColor::fromHex("#09cfed"));
    mapApi.addOverlay(demo_layer_id_, demo_polyline_overlay_id_);
    mapApi.showOverlay(demo_polyline_overlay_id_);
    mapApi.updateLayer(demo_layer_id_);
    mapApi.setRotationAngle(0.0);
    auto bounds = mapApi.getOverlayBounds(demo_polyline_overlay_id_);
    mapApi.setViewBound(bounds);
    mapApi.RequestRender();
    return true;
}

bool MapRuntime::RunDemoDefaultMap() {
    // 启动时 freertos 已完成 Init；勿再 EnsureMapReinitialized，否则 ReleaseBMap 与
    // DataLoop/HTTP 回调并发会导致启动闪退（见 logs run_* SIGSEGV @ SetCenterPoint）。
    if (!ready_) {
        if (!Init(map_width_, map_height_)) {
            SetStatus("demo failed: default map init failed");
            return false;
        }
    }
    SetStatus("demo ok: default map");
    using namespace baidu::rtos_map::view;
    MapComponentApi& mapApi = MapComponentApi::GetInstance();
    const baidu::rtos_map::VDPOINT center{109.002923,34.148465};
    mapApi.setCenterPoint(center);
    // mapApi.setZoom(14.0);
    mapApi.RequestRender();
    return true;
}

bool MapRuntime::RunDemoGeoJsonPathOverview() {
    if (!EnsureMapReinitialized()) {
        SetStatus("demo failed: map reinit failed");
        return false;
    }
    const std::string cache_base = baidu::rtos_map::base::app::getAppCachePath();
    if (cache_base.empty()) {
        SetStatus("demo failed: empty app cache path");
        return false;
    }
    // const std::string kGeoJsonPath = cache_base + "/" + std::string(MAP_ROUTES_GEOJSON_1);
    const std::string kGeoJsonPath = cache_base + "/" + "navi_track_from_log_20260602_1653.geojson";
    if (!ApplyGeoJsonRouteFromFile(kGeoJsonPath)) {
        SetStatus("demo failed: apply geojson");
        return false;
    }
    SetStatus("demo ok: geojson path overview");
    return true;
}

bool MapRuntime::RunDemoWalkingRoutePlan() {
    if (!EnsureMapReinitialized()) {
        SetStatus("demo failed: map reinit failed");
        return false;
    }
    if (!EnsureDemoOverlayLayerAndPolyline()) {
        SetStatus("demo failed: createLayer/CreatePolyline failed");
        return false;
    }
    const std::string cache_base = baidu::rtos_map::base::app::getAppCachePath();
    if (cache_base.empty()) {
        SetStatus("demo failed: empty app cache path");
        return false;
    }
    const std::string geo_full = cache_base + "/" + std::string(MAP_ROUTES_GEOJSON_1);

    baidu_search::WalkingSearchOption option;
    // Coordinate 构造为 (纬度, 经度)。以下为西安附近示例点（勿把经纬顺序写反）。
    option.from.pt = baidu_search::Coordinate(34.144193, 108.995539);
    option.to.pt = baidu_search::Coordinate(34.376023, 108.939273);

    SetStatus("walking route: requesting...");

    baidu_search::SearchApi::GetInstance().RouteSimpleWalkingSearch(
        option,
        [this, geo_full](void*, baidu_search::WalkingSearchResult*, baidu_search::SEARCH_ERROR_CODE errorCode,
                         const std::string&) {
            const int ec = static_cast<int>(errorCode);
            EnqueueMainThreadMapWork([this, ec, geo_full]() {
                if (!ready_.load()) {
                    return;
                }
                if (ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
                    SetStatus("walking route failed: error " + std::to_string(ec));
                    (void)PostMapRenderEvent();
                    return;
                }
                if (!ApplyGeoJsonRouteFromFile(geo_full)) {
                    SetStatus("walking route: display geojson failed");
                    (void)PostMapRenderEvent();
                    return;
                }
                SetStatus("demo ok: walking route (RouteSimpleWalkingSearch)");
            });
        });
    return true;
}

bool MapRuntime::RunDemoWalkingRouteNaviPreview() {
    if (!EnsureMapReinitialized()) {
        SetStatus("demo failed: map reinit failed");
        return false;
    }
    const std::string cache_base = baidu::rtos_map::base::app::getAppCachePath();
    if (cache_base.empty()) {
        SetStatus("demo failed: empty app cache path");
        return false;
    }

    baidu_search::WalkingSearchOption option;
    option.from.pt = baidu_search::Coordinate(34.144193, 108.995539);
    option.to.pt = baidu_search::Coordinate(34.376023, 108.939273);

    SetStatus("walking route (navi preview): requesting...");

    baidu_search::SearchApi::GetInstance().RouteSimpleWalkingSearch(
        option,
        [this](void*, baidu_search::WalkingSearchResult*, baidu_search::SEARCH_ERROR_CODE errorCode,
               const std::string&) {
            const int ec = static_cast<int>(errorCode);
            EnqueueMainThreadMapWork([this, ec]() {
                if (!ready_.load()) {
                    return;
                }
                if (ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
                    SetStatus("walking route (navi preview) failed: error " + std::to_string(ec));
                    (void)PostMapRenderEvent();
                    return;
                }
                const bool navi_ok = baidu::rtos_map::navi::NaviApi::GetInstance()->Init(
                    std::string(MAP_ROUTES_DATA_1),
                    [this](bool init_success) {
                        if (!ready_.load()) {
                            return;
                        }
                        if (!init_success) {
                            SetStatus("walking route (navi preview): NaviApi::Init failed");
                        } else {
                            SetStatus("demo ok: walking route navi preview (routes_1.data, no StartNavi)");
                        }
                        (void)PostMapRenderEvent();
                    });
                if (!navi_ok) {
                    SetStatus("walking route (navi preview): NaviApi::Init rejected (license?)");
                    (void)PostMapRenderEvent();
                }
            });
        });
    return true;
}

bool MapRuntime::RunDemoWalkingRouteNavi() {
    if (!EnsureMapReinitialized()) {
        SetStatus("demo failed: map reinit failed");
        return false;
    }
    const uint64_t task_id = active_demo_task_id_.load();
    const Coordinate walk_plan_c = Coordinate(40.133937, 116.29665);
    const Coordinate begin_point_c = Coordinate(40.104199, 116.313175);

    WalkingSearchOption option;
    option.from.pt = begin_point_c;
    option.to.pt = walk_plan_c;

    auto start_walking_search = [this, task_id, option]() {
        baidu_search::SearchApi::GetInstance().RouteSimpleWalkingSearch(
            option,
            [this, task_id](void*, baidu_search::WalkingSearchResult* result, baidu_search::SEARCH_ERROR_CODE errorCode, const std::string&) {
                const int ec = static_cast<int>(errorCode);
                EnqueueMainThreadMapWork([this, ec, task_id]() {
                    if (!ready_.load() || task_id != active_demo_task_id_.load()) {
                        return;
                    }
                    if (ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
                        SetStatus("walking route navi failed: error " + std::to_string(ec));
                        (void)PostMapRenderEvent();
                        return;
                    }

                    std::vector<std::string> route_files{"routes_1.data", "guidebook_route.data"};
                    auto* navi = baidu::rtos_map::navi::NaviApi::GetInstance();

                    const bool navi_ok = navi->Init(
                        route_files,
                        [this, navi, task_id, route_files](bool init_success) {
                            if (!ready_.load() || task_id != active_demo_task_id_.load()) {
                                return;
                            }
                            if (!init_success) {
                                SetStatus("walking route navi: NaviApi::Init failed");
                            } else {
                                navi->RegisterGuideInfoCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, const std::string& guideInfo) {
                                    fprintf(stderr, "[Navi] 诱导信息 type=%d info=%s\n", static_cast<int>(naviType), guideInfo.c_str());
                                    EnqueueMainThreadMapWork([this, guideInfo, task_id]() {
                                        if (task_id != active_demo_task_id_.load()) return;
                                        SetStatus("navi guide: " + guideInfo);
                                        (void)PostMapRenderEvent();
                                    });
                                });
                                navi->RegisterYawingCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, baidu::rtos_map::navi::NaviYawingStatus yawingStatus) {
                                    fprintf(stderr, "[Navi] 偏航 type=%d status=%d\n", static_cast<int>(naviType), static_cast<int>(yawingStatus));
                                    EnqueueMainThreadMapWork([this, yawingStatus, task_id]() {
                                        if (task_id != active_demo_task_id_.load()) return;
                                        SetStatus("navi yawing: " + std::to_string(static_cast<int>(yawingStatus)));
                                        (void)PostMapRenderEvent();
                                    });
                                });
                                navi->RegisterRemainDistanceCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, int remainDistance) {
                                    fprintf(stderr, "[Navi] 剩余里程 type=%d distance=%d\n", static_cast<int>(naviType), remainDistance);
                                    EnqueueMainThreadMapWork([this, remainDistance, task_id]() {
                                        if (task_id != active_demo_task_id_.load()) return;
                                        SetStatus("navi remain distance: " + std::to_string(remainDistance) + "m");
                                        (void)PostMapRenderEvent();
                                    });
                                });
                                navi->RegisterRemainTimeCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, int remainTime) {
                                    fprintf(stderr, "[Navi] 剩余时间 type=%d time=%d\n", static_cast<int>(naviType), remainTime);
                                    EnqueueMainThreadMapWork([this, remainTime, task_id]() {
                                        if (task_id != active_demo_task_id_.load()) return;
                                        SetStatus("navi remain time: " + std::to_string(remainTime) + "s");
                                        (void)PostMapRenderEvent();
                                    });
                                });
                                navi->RegisterTrackCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, int stepIndex, const std::string& currentLocation, const std::string& nextPointOnStep, const std::string& routeInfo) {
                                    fprintf(stderr, "[Navi] 最近step type=%d step=%d loc=%s next=%s\n",
                                            static_cast<int>(naviType), stepIndex, currentLocation.c_str(), nextPointOnStep.c_str());
                                    (void)routeInfo;
                                    EnqueueMainThreadMapWork([this, task_id, stepIndex]() {
                                        if (task_id != active_demo_task_id_.load()) return;
                                        SetStatus("navi nearest step: " + std::to_string(stepIndex));
                                        (void)PostMapRenderEvent();
                                    });
                                });

                                navi->SetNaviType(baidu::rtos_map::navi::NaviType::WALKING);
                                navi->setNaviViewMode(baidu::rtos_map::navi::NavViewMode::FOLLOW);
                                navi->StartNavi();
                                SetStatus("demo ok: walking route navi");

                                std::thread([this, task_id, navi, route_files]() {
                                    if (task_id != active_demo_task_id_.load()) return;
                                    auto navi_points = navi_simulation_data(route_files);
                                    if (navi_points.empty()) {
                                        fprintf(stderr, "[Navi] NaviSimulationData is empty.\n");
                                        return;
                                    }
                                    {
                                        std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
                                        walking_route_navi_state_ = WalkingRouteNaviState{};
                                        walking_route_navi_state_.active = true;
                                        walking_route_navi_state_.paused = walking_route_navi_paused_.load();
                                        walking_route_navi_state_.completed = false;
                                        walking_route_navi_state_.total_points = navi_points.size();
                                    }
                                    for (size_t idx = 0; idx < navi_points.size(); idx++) {
                                        if (!ready_.load() || task_id != active_demo_task_id_.load()) break;
                                        while (walking_route_navi_paused_.load()) {
                                            {
                                                std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
                                                walking_route_navi_state_.paused = true;
                                            }
                                            if (!ready_.load() || task_id != active_demo_task_id_.load()) return;
                                            std::this_thread::sleep_for(std::chrono::milliseconds(100));
                                        }
                                        const NaviPoint point = navi_points[idx];
                                        {
                                            std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
                                            walking_route_navi_state_.active = true;
                                            walking_route_navi_state_.paused = false;
                                            walking_route_navi_state_.completed = false;
                                            walking_route_navi_state_.current_index = idx + 1;
                                            walking_route_navi_state_.total_points = navi_points.size();
                                            walking_route_navi_state_.progress_ratio =
                                                static_cast<double>(idx + 1) / static_cast<double>(navi_points.size());
                                            walking_route_navi_state_.lng = point.lng;
                                            walking_route_navi_state_.lat = point.lat;
                                            walking_route_navi_state_.heading = point.dir;
                                        }
                                        EnqueueMainThreadMapWork([this, navi, point, task_id]() {
                                            if (!ready_.load() || task_id != active_demo_task_id_.load()) return;
                                            baidu::rtos_map::navi::location::Location loc(point.lat, point.lng);
                                            loc.setDirection(point.dir);
                                            navi->UpdateCompass(point.dir * M_PI / 180.0);
                                            navi->UpdateLocation(loc);
                                        });
                                        for (int wait_ms = 0; wait_ms < 800; wait_ms += 100) {
                                            if (!ready_.load() || task_id != active_demo_task_id_.load()) return;
                                            if (walking_route_navi_paused_.load()) break;
                                            std::this_thread::sleep_for(std::chrono::milliseconds(100));
                                        }
                                    }
                                    {
                                        std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
                                        if (task_id == active_demo_task_id_.load() && ready_.load()) {
                                            walking_route_navi_state_.active = false;
                                            walking_route_navi_state_.paused = false;
                                            walking_route_navi_state_.completed = true;
                                            walking_route_navi_state_.progress_ratio =
                                                walking_route_navi_state_.total_points > 0 ? 1.0 : 0.0;
                                        } else {
                                            walking_route_navi_state_.active = false;
                                            walking_route_navi_state_.paused = false;
                                        }
                                    }
                                }).detach();
                            }
                            (void)PostMapRenderEvent();
                        });
                    if (!navi_ok) {
                        SetStatus("walking route navi: NaviApi::Init rejected (license?)");
                        (void)PostMapRenderEvent();
                    }
                });
            });
    };

    WalkPlanSearchOption wp_option;
    wp_option.from.type = 2;
    wp_option.from.keyword = "百度大厦C座";
    wp_option.from.keyword2 = "";
    wp_option.from.xy = "12947459,4846464";
    wp_option.from.pt = walk_plan_c;
    wp_option.to = wp_option.from;
    wp_option.run_dis = 5;
    wp_option.spath_type = 1;
    wp_option.rp_format = "pb";

    SetStatus("walking route navi: requesting walk plan...");

    baidu_search::SearchApi::GetInstance().RouteWalkPlanSearch(
        wp_option,
        [this, task_id, start_walking_search](void*, baidu_search::WalkPlanSearchResult* result, baidu_search::SEARCH_ERROR_CODE errorCode, const std::string&) {
            const int ec = static_cast<int>(errorCode);
            fprintf(stderr, "[Search] RouteWalkPlanSearch error_code=%d result=%s\n", ec, result ? "ok" : "null");
            EnqueueMainThreadMapWork([this, ec, task_id, start_walking_search]() {
                if (!ready_.load() || task_id != active_demo_task_id_.load()) {
                    return;
                }
                if (ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
                    SetStatus("walk plan failed: error " + std::to_string(ec));
                    (void)PostMapRenderEvent();
                    return;
                }
                SetStatus("walking route navi: requesting route...");
                (void)PostMapRenderEvent();
                start_walking_search();
            });
        });
    return true;
}

bool MapRuntime::RunDemoDrawMarker() {
    if (!EnsureMapReinitialized()) {
        SetStatus("demo failed: map reinit failed");
        return false;
    }
    using namespace baidu::rtos_map::view;
    MapComponentApi& mapApi = MapComponentApi::GetInstance();
    if (demo_layer_id_ < 0) {
        demo_layer_id_ = mapApi.createLayer(LayerType::OVERLAYER, "DemoOverlayLayer");
    }
    if (demo_layer_id_ < 0) {
        SetStatus("demo failed: createLayer failed");
        return false;
    }
    if (demo_marker_overlay_id_ < 0) {
        demo_marker_overlay_id_ = mapApi.CreateMarker();
    }
    if (demo_marker_overlay_id_ < 0) {
        SetStatus("demo failed: CreateMarker failed");
        return false;
    }

    const baidu::rtos_map::VDPOINT center{116.404780, 39.926020};
    mapApi.setCenterPoint(center);
    const baidu::rtos_map::VDPOINT markerCenter{116.404, 39.916};
    mapApi.setMarkerPosition(demo_marker_overlay_id_, center);
    mapApi.setMarkerIcon(demo_marker_overlay_id_, baidu::rtos_map::base::app::getResPath() + "mapres/location.png");
    mapApi.setMarkerSize(demo_marker_overlay_id_, VSize(60, 76));
    mapApi.setMarkerAngle(demo_marker_overlay_id_, 45.0 * M_PI / 180);
    // Painter::drawMarker 采用中心绘制（drawImage 以 -w/2,-h/2 开始），
    // 因此底部居中锚点偏移应为 (0, -h/2)。
    mapApi.setMarkerOffset(demo_marker_overlay_id_, VSize(0, 0));
    mapApi.addOverlay(demo_layer_id_, demo_marker_overlay_id_);
    mapApi.showOverlay(demo_marker_overlay_id_);
    mapApi.updateLayer(demo_layer_id_);
    mapApi.RequestRender();
    SetStatus("demo ok: draw marker");
    return true;
}

bool MapRuntime::RunDemoRouteTileDownload() {
    if (!EnsureMapReinitialized()) {
        SetStatus("demo failed: route tile download init failed");
        return false;
    }
    SetStatus("demo ok: route tile download");
    return true;
}
#endif

#if !ENABLE_MAPSDK
bool MapRuntime::RunDemoWalkingRoutePlan() {
    return false;
}

bool MapRuntime::EnsureDemoOverlayLayerAndPolyline() {
    return false;
}

bool MapRuntime::ApplyGeoJsonRouteFromFile(const std::string&) {
    return false;
}
#endif

void MapRuntime::ZoomIn() {
#if ENABLE_MAPSDK
    if (!ready_) return;
    auto& mapApi = baidu::rtos_map::view::MapComponentApi::GetInstance();
    mapApi.zoomIn();
    mapApi.RequestRender();
#endif
}

void MapRuntime::ZoomOut() {
#if ENABLE_MAPSDK
    if (!ready_) return;
    auto& mapApi = baidu::rtos_map::view::MapComponentApi::GetInstance();
    mapApi.zoomOut();
    mapApi.RequestRender();
#endif
}

void MapRuntime::RotateBy(double radians) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    const double delta_degrees = radians * 180.0 / M_PI;
    SetRotationAngle(current_rotation_deg_ + delta_degrees);
#else
    (void)radians;
#endif
}

void MapRuntime::SetRotationAngle(double degrees) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    auto& mapApi = baidu::rtos_map::view::MapComponentApi::GetInstance();
    current_rotation_deg_ = degrees;
    mapApi.setRotationAngle(degrees * M_PI / 180.0);
    mapApi.RequestRender();
#else
    (void)degrees;
#endif
}

double MapRuntime::GetRotationAngle() const {
#if ENABLE_MAPSDK
    if (!ready_) return 0.0;
    return current_rotation_deg_;
#else
    return 0.0;
#endif
}

void MapRuntime::SetZoomLevel(float zoom) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    auto& mapApi = baidu::rtos_map::view::MapComponentApi::GetInstance();
    mapApi.setZoom(zoom);
    mapApi.RequestRender();
#else
    (void)zoom;
#endif
}

void MapRuntime::SetCenterPoint(double lng, double lat) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    auto& mapApi = baidu::rtos_map::view::MapComponentApi::GetInstance();
    mapApi.setCenterPoint(baidu::rtos_map::VDPOINT{lng, lat});
    mapApi.RequestRender();
#else
    (void)lng;
    (void)lat;
#endif
}

bool MapRuntime::GetCenterPoint(double& lng, double& lat) const {
#if ENABLE_MAPSDK
    if (!ready_) {
        lng = 116.397463;
        lat = 39.908736;
        return false;
    }
    baidu::rtos_map::VDPOINT center =
        baidu::rtos_map::view::MapComponentApi::GetInstance().ScreenPixelToLatLng(
            baidu::rtos_map::VDPOINT(0.0, 0.0));
    lng = center.x;
    lat = center.y;
    return true;
#else
    lng = 116.397463;
    lat = 39.908736;
    return false;
#endif
}

float MapRuntime::GetZoomLevel() const {
#if ENABLE_MAPSDK
    if (!ready_) return 0.0f;
    return baidu::rtos_map::view::MapComponentApi::GetInstance().getZoom();
#else
    return 0.0f;
#endif
}

void MapRuntime::Shutdown() {
    active_demo_task_id_.fetch_add(1);
#if ENABLE_MAPSDK
    if (ready_) {
        baidu::rtos_map::view::MapComponentApi::GetInstance().MarkComponentAlive(false);
    }
#endif
    ready_ = false;
    demo_layer_id_ = -1;
    demo_polyline_overlay_id_ = -1;
    demo_marker_overlay_id_ = -1;
    {
        std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
        walking_route_navi_state_.active = false;
        walking_route_navi_state_.paused = false;
    }
}

void MapRuntime::SetCanvasContext(void* canvas_context) {
    canvas_context_ = canvas_context;
}

bool MapRuntime::IsReady() const {
    return ready_.load();
}

std::string MapRuntime::LastStatus() const {
    std::lock_guard<std::mutex> lk(status_mtx_);
    return status_;
}

void MapRuntime::ToggleWalkingRouteNaviPause() {
    const bool paused = !walking_route_navi_paused_.load();
    walking_route_navi_paused_.store(paused);
    SetStatus(paused ? "walking route navi: paused" : "walking route navi: resumed");
    (void)PostMapRenderEvent();
}

bool MapRuntime::IsWalkingRouteNaviPaused() const {
    return walking_route_navi_paused_.load();
}

void MapRuntime::StopWalkingRouteNavi() {
    active_demo_task_id_.fetch_add(1);
    walking_route_navi_paused_.store(false);
    {
        std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
        walking_route_navi_state_ = WalkingRouteNaviState{};
    }
#if ENABLE_MAPSDK
    (void)baidu::rtos_map::navi::NaviApi::GetInstance()->ExitNavi();
#endif
}

MapRuntime::WalkingRouteNaviState MapRuntime::GetWalkingRouteNaviState() const {
    std::lock_guard<std::mutex> lk(walking_route_navi_state_mtx_);
    WalkingRouteNaviState state = walking_route_navi_state_;
    state.paused = walking_route_navi_paused_.load();
    return state;
}
