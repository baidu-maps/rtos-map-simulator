#include "map_runtime.h"
#include "app_config.h"

#if ENABLE_MAPSDK
#include "auth_license_api.h"
#include "base_api.h"
#include "route_tile_runtime.h"
#include "v_config.h"
#include "freertos_app.h"
#include "search/common/search_error_code.h"
#include "search/search_api.h"
#include "navi_api.h"
#include "MapCanvasImpl.h"
#include "map/view_touch_define.h"
#include "map/view_rotation_define.h"
#include "map/v_image.h"
#include "utils.h"
#include "image_provider_impl.h"
#include <memory>
#endif

#include <chrono>
#include <cmath>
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

double NormalizeRotationDegrees(double degrees) {
    degrees = std::fmod(degrees, 360.0);
    if (degrees > 360.0) {
        degrees -= 360.0;
    } else if (degrees < -360.0) {
        degrees += 360.0;
    }
    return degrees;
}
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
                baidu::rtos_map::image::VImage::SetImageProvider(
                    std::make_shared<ImageProviderSimulatorImpl>());
                mapHandle_ = MapViewApi::Create();
                auto canvas = std::make_shared<MapCanvasImpl>();
                canvas->setCanvas(canvas_context_);
                canvas->setCanvasSize(width, height);
                MapViewApi::SetCanvas(mapHandle_, canvas);
                MapViewApi::SetSize(mapHandle_, width, height);
                MapViewApi::SetUIThreadFunc(mapHandle_, []() {
                    PostMapRenderEvent();
                });
                MapViewApi::InitMap(mapHandle_);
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
        baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
    }
#endif
}

bool MapRuntime::OnTouchDown(float x, float y) {
#if ENABLE_MAPSDK
    if (!ready_) {
        return false;
    }
    auto event = MakeSingleTouchEvent(baidu::rtos_map::view::TouchEvent::Type::TOUCH_START, x, y);
    return baidu::rtos_map::view::MapViewApi::OnTouchDown(mapHandle_, event);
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
    return baidu::rtos_map::view::MapViewApi::OnTouchMove(mapHandle_, event);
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
    return baidu::rtos_map::view::MapViewApi::OnTouchUp(mapHandle_, event);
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
    return baidu::rtos_map::view::MapViewApi::OnRotationStart(mapHandle_, event);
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
    return baidu::rtos_map::view::MapViewApi::OnRotation(mapHandle_, event);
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
    return baidu::rtos_map::view::MapViewApi::OnRotationEnd(mapHandle_, event);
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
    walking_route_navi_ready_to_start_.store(false);
    walking_route_navi_started_.store(false);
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
        MapViewApi::Destroy(mapHandle_);
        mapHandle_ = kInvalidMapViewHandle;
        ready_ = false;
    }
    demo_layer_id_ = -1;
    demo_polyline_overlay_id_ = -1;
    demo_marker_overlay_id_ = -1;
    return Init(map_width_, map_height_);
}

bool MapRuntime::EnsureDemoOverlayLayerAndPolyline() {
    using namespace baidu::rtos_map::view;
    if (demo_layer_id_ < 0) {
        demo_layer_id_ = MapViewApi::createLayer(mapHandle_, LayerType::OVERLAYER, "DemoOverlayLayer");
    }
    if (demo_layer_id_ < 0) {
        return false;
    }
    if (demo_polyline_overlay_id_ < 0) {
        demo_polyline_overlay_id_ = MapViewApi::CreatePolyline(mapHandle_);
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
    MapViewApi::setPolylinePointsURI(mapHandle_, demo_polyline_overlay_id_, geojson_abs_path);
    MapViewApi::setPolylineLineWidth(mapHandle_, demo_polyline_overlay_id_, 12);
    MapViewApi::setPolylineFillColor(mapHandle_, demo_polyline_overlay_id_, baidu::rtos_map::VColor::fromHex("#09cfed"));
    MapViewApi::addOverlay(mapHandle_, demo_layer_id_, demo_polyline_overlay_id_);
    MapViewApi::showOverlay(mapHandle_, demo_polyline_overlay_id_);
    MapViewApi::updateLayer(mapHandle_, demo_layer_id_);
    MapViewApi::setRotationAngle(mapHandle_, 0.0);
    auto bounds = MapViewApi::getOverlayBounds(mapHandle_, demo_polyline_overlay_id_);
    MapViewApi::setViewBound(mapHandle_, bounds);
    MapViewApi::RequestRender(mapHandle_);
    return true;
}

bool MapRuntime::RunDemoDefaultMap() {
    if (!EnsureMapReinitialized()) {
        SetStatus("demo failed: map reinit failed");
        return false;
    }
    using namespace baidu::rtos_map::view;
    SetStatus("demo ok: default map");
    const baidu::rtos_map::VDPOINT center{109.002923,34.148465};
    MapViewApi::setCenterPoint(mapHandle_, center);
    MapViewApi::RequestRender(mapHandle_);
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
    const std::string kGeoJsonPath = cache_base + "/" + "routes_1.geojson";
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
                    }, mapHandle_);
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
    const Coordinate walk_plan_c = Coordinate(40.017103, 116.380834);   // 奥林匹克森林公园
    const Coordinate begin_point_c = Coordinate(40.049573, 116.302275); // 百度大厦

    WalkingSearchOption option;
    option.from.pt = begin_point_c;
    option.to.pt = walk_plan_c;

    WalkPlanSearchOption wp_option;
    wp_option.from.type = 2;
    wp_option.from.keyword = "百度大厦C座";
    wp_option.from.keyword2 = "";
    wp_option.from.pt = walk_plan_c;
    wp_option.to = wp_option.from;
    wp_option.run_dis = 4;
    wp_option.spath_type = 1;
    wp_option.rp_format = "pb";

    auto start_navi = [this, task_id]() {
        std::vector<std::string> route_files{"routes_1.data", "guidebook_route.data"};
        auto* navi = baidu::rtos_map::navi::NaviApi::GetInstance();
        const auto handle = mapHandle_;

        const bool navi_ok = navi->Init(
            route_files,
            [this, navi, task_id, route_files, handle](bool init_success) {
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
                            if (walking_route_navi_paused_.load()) return;
                            SetStatus("navi guide: " + guideInfo);
                            (void)PostMapRenderEvent();
                        });
                    });
                    navi->RegisterYawingCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, baidu::rtos_map::navi::NaviYawingStatus yawingStatus) {
                        fprintf(stderr, "[Navi] 偏航 type=%d status=%d\n", static_cast<int>(naviType), static_cast<int>(yawingStatus));
                        EnqueueMainThreadMapWork([this, yawingStatus, task_id]() {
                            if (task_id != active_demo_task_id_.load()) return;
                            SetStatus("navi yawing: " + std::to_string(static_cast<int>(yawingStatus)));
                            if (yawingStatus == baidu::rtos_map::navi::NaviYawingStatus::YAWING) {
                                walking_route_navi_paused_.exchange(true);
                            }
                            (void)PostMapRenderEvent();
                        });
                    });
                    navi->RegisterRemainDistanceCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, int remainDistance) {
                        fprintf(stderr, "[Navi] 剩余里程 type=%d distance=%d\n", static_cast<int>(naviType), remainDistance);
                        EnqueueMainThreadMapWork([this, remainDistance, task_id]() {
                            if (task_id != active_demo_task_id_.load()) return;
                            if (walking_route_navi_paused_.load()) return;
                            SetStatus("navi remain distance: " + std::to_string(remainDistance) + "m");
                            (void)PostMapRenderEvent();
                        });
                    });
                    navi->RegisterRemainTimeCallback([this, task_id](baidu::rtos_map::navi::NaviType naviType, int remainTime) {
                        fprintf(stderr, "[Navi] 剩余时间 type=%d time=%d\n", static_cast<int>(naviType), remainTime);
                        EnqueueMainThreadMapWork([this, remainTime, task_id]() {
                            if (task_id != active_demo_task_id_.load()) return;
                            if (walking_route_navi_paused_.load()) return;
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
                            if (walking_route_navi_paused_.load()) return;
                            SetStatus("navi nearest step: " + std::to_string(stepIndex));
                            (void)PostMapRenderEvent();
                        });
                    });

                    walking_route_navi_ready_to_start_.store(true);
                    SetStatus("walking route navi: ready, click Start to begin");

                    std::thread([this, task_id, navi, route_files]() {
                        if (task_id != active_demo_task_id_.load()) return;

                        while (!walking_route_navi_started_.load()) {
                            if (!ready_.load() || task_id != active_demo_task_id_.load()) return;
                            std::this_thread::sleep_for(std::chrono::milliseconds(100));
                        }

                        // 模拟数据
                        auto navi_points = navi_yawing_simulation_data(route_files, 0.39);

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
                            for (int wait_ms = 0; wait_ms < 400; wait_ms += 100) {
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
            }, handle);
        if (!navi_ok) {
            SetStatus("walking route navi: NaviApi::Init rejected (license?)");
            (void)PostMapRenderEvent();
        }
    };

    struct SearchState {
        bool route_done{false};
        bool walk_plan_done{false};
        bool navi_started{false};
        int route_ec{0};
        int walk_plan_ec{0};
    };
    auto search_state = std::make_shared<SearchState>();

    auto try_start_navi = [this, task_id, search_state, start_navi]() {
        if (!ready_.load() || task_id != active_demo_task_id_.load()) {
            return;
        }
        if (search_state->navi_started || !search_state->route_done || !search_state->walk_plan_done) {
            return;
        }
        if (search_state->route_ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
            SetStatus("walking route navi failed: route error " + std::to_string(search_state->route_ec));
            (void)PostMapRenderEvent();
            return;
        }
        if (search_state->walk_plan_ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
            SetStatus("walk plan failed: error " + std::to_string(search_state->walk_plan_ec));
            (void)PostMapRenderEvent();
            return;
        }
        search_state->navi_started = true;
        SetStatus("walking route navi: initializing navi...");
        (void)PostMapRenderEvent();
        start_navi();
    };

    SetStatus("walking route navi: requesting route and walk plan...");
    (void)PostMapRenderEvent();

    baidu_search::SearchApi::GetInstance().RouteSimpleWalkingSearch(
        option,
        [this, task_id, search_state, try_start_navi](void*, baidu_search::WalkingSearchResult* result, baidu_search::SEARCH_ERROR_CODE errorCode, const std::string&) {
            const int ec = static_cast<int>(errorCode);
            fprintf(stderr, "[Search] RouteSimpleWalkingSearch error_code=%d result=%s\n", ec, result ? "ok" : "null");
            EnqueueMainThreadMapWork([this, ec, task_id, search_state, try_start_navi]() {
                if (!ready_.load() || task_id != active_demo_task_id_.load()) {
                    return;
                }
                search_state->route_done = true;
                search_state->route_ec = ec;
                try_start_navi();
            });
        });

    baidu_search::SearchApi::GetInstance().RouteWalkPlanSearch(
        wp_option,
        [this, task_id, search_state, try_start_navi](void*, baidu_search::WalkPlanSearchResult* result, baidu_search::SEARCH_ERROR_CODE errorCode, const std::string&) {
            const int ec = static_cast<int>(errorCode);
            fprintf(stderr, "[Search] RouteWalkPlanSearch error_code=%d result=%s\n", ec, result ? "ok" : "null");
            EnqueueMainThreadMapWork([this, ec, task_id, search_state, try_start_navi]() {
                if (!ready_.load() || task_id != active_demo_task_id_.load()) {
                    return;
                }
                search_state->walk_plan_done = true;
                search_state->walk_plan_ec = ec;
                try_start_navi();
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
    if (demo_layer_id_ < 0) {
        demo_layer_id_ = MapViewApi::createLayer(mapHandle_, LayerType::OVERLAYER, "DemoOverlayLayer");
    }
    if (demo_layer_id_ < 0) {
        SetStatus("demo failed: createLayer failed");
        return false;
    }
    if (demo_marker_overlay_id_ < 0) {
        demo_marker_overlay_id_ = MapViewApi::CreateMarker(mapHandle_);
    }
    if (demo_marker_overlay_id_ < 0) {
        SetStatus("demo failed: CreateMarker failed");
        return false;
    }

    const baidu::rtos_map::VDPOINT center{116.404780, 39.926020};
    MapViewApi::setCenterPoint(mapHandle_, center);
    MapViewApi::setMarkerPosition(mapHandle_, demo_marker_overlay_id_, center);
    MapViewApi::setMarkerIcon(mapHandle_, demo_marker_overlay_id_, baidu::rtos_map::base::app::getResPath() + "mapres/location.png");
    MapViewApi::setMarkerSize(mapHandle_, demo_marker_overlay_id_, VSize(60, 76));
    MapViewApi::setMarkerAngle(mapHandle_, demo_marker_overlay_id_, 45.0 * M_PI / 180);
    MapViewApi::setMarkerOffset(mapHandle_, demo_marker_overlay_id_, VSize(0, 0));
    MapViewApi::addOverlay(mapHandle_, demo_layer_id_, demo_marker_overlay_id_);
    MapViewApi::showOverlay(mapHandle_, demo_marker_overlay_id_);
    MapViewApi::updateLayer(mapHandle_, demo_layer_id_);
    MapViewApi::RequestRender(mapHandle_);
    status_ = "demo ok: draw marker";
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
    baidu::rtos_map::view::MapViewApi::zoomIn(mapHandle_);
    baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
#endif
}

void MapRuntime::ZoomOut() {
#if ENABLE_MAPSDK
    if (!ready_) return;
    baidu::rtos_map::view::MapViewApi::zoomOut(mapHandle_);
    baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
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
    current_rotation_deg_ = degrees;
    baidu::rtos_map::view::MapViewApi::setRotationAngle(mapHandle_, degrees * M_PI / 180.0);
    baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
#else
    (void)degrees;
#endif
}

double MapRuntime::GetRotationAngle() const {
#if ENABLE_MAPSDK
    if (!ready_) return 0.0;
    double radians = baidu::rtos_map::view::MapViewApi::getRotationAngle(mapHandle_);
    return NormalizeRotationDegrees(radians * 180.0 / M_PI);
#else
    return 0.0;
#endif
}

void MapRuntime::SetZoomLevel(float zoom) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    baidu::rtos_map::view::MapViewApi::setZoom(mapHandle_, zoom);
    baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
#else
    (void)zoom;
#endif
}

void MapRuntime::SetCenterPoint(double lng, double lat) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    baidu::rtos_map::view::MapViewApi::setCenterPoint(mapHandle_, baidu::rtos_map::VDPOINT{lng, lat});
    baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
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
        baidu::rtos_map::view::MapViewApi::ScreenPixelToLatLng(mapHandle_,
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
    return baidu::rtos_map::view::MapViewApi::getZoom(mapHandle_);
#else
    return 0.0f;
#endif
}

void MapRuntime::SetMapStyle(int theme_id) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    baidu::rtos_map::view::MapViewApi::SetMapStyle(mapHandle_, theme_id);
    baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
#else
    (void)theme_id;
#endif
}

void MapRuntime::SetMapStylePath(const std::string& style_path) {
#if ENABLE_MAPSDK
    if (!ready_) return;
    baidu::rtos_map::view::MapViewApi::SetMapStyle(mapHandle_, style_path);
    baidu::rtos_map::view::MapViewApi::RequestRender(mapHandle_);
#else
    (void)style_path;
#endif
}

void MapRuntime::Shutdown() {
    active_demo_task_id_.fetch_add(1);
#if ENABLE_MAPSDK
    if (ready_) {
        baidu::rtos_map::view::MapViewApi::Destroy(mapHandle_);
        mapHandle_ = baidu::rtos_map::view::kInvalidMapViewHandle;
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

void MapRuntime::StartWalkingRouteNavi() {
#if ENABLE_MAPSDK
    if (!ready_.load()) {
        status_ = "walking route navi: map not ready";
        (void)PostMapRenderEvent();
        return;
    }
    if (!walking_route_navi_ready_to_start_.load()) {
        status_ = "walking route navi: not initialized";
        (void)PostMapRenderEvent();
        return;
    }
    if (walking_route_navi_started_.load()) {
        status_ = "walking route navi: already started";
        (void)PostMapRenderEvent();
        return;
    }
    auto* navi = baidu::rtos_map::navi::NaviApi::GetInstance();
    navi->SetNaviType(baidu::rtos_map::navi::NaviType::WALKING);
    navi->setNaviViewMode(baidu::rtos_map::navi::NavViewMode::FOLLOW);
    navi->StartNavi();
    walking_route_navi_started_.store(true);
    status_ = "demo ok: walking route navi";
    (void)PostMapRenderEvent();
#endif
}

void MapRuntime::SetNaviSimPointIntervalM(double interval_m) {
    if (interval_m > 0.0) {
        navi_sim_point_interval_m_ = interval_m;
    }
}

double MapRuntime::GetNaviSimPointIntervalM() const {
    return navi_sim_point_interval_m_;
}

void MapRuntime::StartWalkingRouteNaviWithTrack() {
#if ENABLE_MAPSDK
    if (!ready_.load()) {
        status_ = "walking route navi: map not ready";
        (void)PostMapRenderEvent();
        return;
    }
    if (!walking_route_navi_ready_to_start_.load()) {
        status_ = "walking route navi: not initialized";
        (void)PostMapRenderEvent();
        return;
    }
    if (walking_route_navi_started_.load()) {
        status_ = "walking route navi: already started";
        (void)PostMapRenderEvent();
        return;
    }
    auto* navi = baidu::rtos_map::navi::NaviApi::GetInstance();
    navi->EnableTrackRecording(true);
    navi->SetNaviType(baidu::rtos_map::navi::NaviType::WALKING);
    navi->setNaviViewMode(baidu::rtos_map::navi::NavViewMode::FOLLOW);
    navi->StartNavi();
    walking_route_navi_started_.store(true);
    status_ = "demo ok: walking route navi (recording track)";
    (void)PostMapRenderEvent();
#endif
}
