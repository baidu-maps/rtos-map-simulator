#include "freertos_app.h"

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "js_runtime.h"
#include "map_runtime.h"
#include "mecp_runtime.h"
#include "offline_runtime.h"
#include "route_tile_runtime.h"
#include "poi_search_runtime.h"
#include "geocode_search_runtime.h"
#include "route_navi_demo.h"
#include "route_search_runtime.h"
#include "demo/multi_map_page.h"

#include <SDL.h>
#include <atomic>
#include <iostream>
#include <thread>
#include <deque>
#include <future>
#include <functional>
#include <mutex>
#include <string>

namespace {
const int kMapWidth = simulator::GetMapWidth();
const int kMapHeight = simulator::GetMapHeight();

MapRuntime g_map;
JsRuntime g_js;
OfflineRuntime g_offline;
ReverseGeocodeRuntime g_reverse_geocode;
RouteTileRuntime g_route;
RouteSearchRuntime g_route_search;
PoiSearchRuntime g_poi_search;
GeoCodeSearchRuntime g_geocode_search;
MecpRuntime g_mecp;
void* g_canvas_context = nullptr;
std::atomic<bool> g_accept_render_events{false};
std::atomic<bool> g_render_pending{false};
std::atomic<int> g_active_demo_id{static_cast<int>(MapRuntime::DemoId::DEFAULT_MAP)};
std::mutex g_render_sync_mtx;
std::deque<std::shared_ptr<std::promise<void>>> g_render_sync_waiters;
std::mutex g_main_map_work_mtx;
std::deque<std::function<void()>> g_main_map_work_queue;
// QuickJS 启动脚本路径，默认相对当前工作目录；可由 SetMapAppScriptPath 覆盖为 exe 同目录的绝对路径。
std::string g_js_script_path = "scripts/demo.js";

bool ShouldDispatchMapRequestRender() {
    const int active = g_active_demo_id.load();
    // 右侧控制台类 demo 和 MULTI_MAP 不调用默认地图 RequestRender，
    // 但仍须处理主线程工作队列（HTTP/离线回调等）。
    return active != static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD) &&
           active != static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD) &&
           active != static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE) &&
           active != static_cast<int>(MapRuntime::DemoId::MULTI_MAP) &&
           active != static_cast<int>(MapRuntime::DemoId::MECP_DEMO);
}
}

void SetMapAppScriptPath(const std::string& path) {
    g_js_script_path = path;
}

static void RenderTask(void*) {
    g_map.SetCanvasContext(g_canvas_context);
    g_accept_render_events.store(true);
    g_map.Init(kMapWidth, kMapHeight);
    std::cout << "MapRuntime: " << g_map.LastStatus() << std::endl;
    vTaskDelete(nullptr);
}

static void JsTask(void*) {
    g_js.Init();
    g_js.EvalFile(g_js_script_path.c_str());
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void SchedulerThread() {
    xTaskCreate(RenderTask, "Render", 8192, nullptr, 3, nullptr);
    xTaskCreate(JsTask, "QuickJS", 4096, nullptr, 2, nullptr);
    vTaskStartScheduler();
}

void SetMapCanvasContext(void* canvas_context) {
    g_canvas_context = canvas_context;
}

void StartMapAppSchedulerAsync() {
    std::thread(SchedulerThread).detach();
}

bool PostMapRenderEvent() {
    // 允许在初始化阶段也投递一次渲染事件（避免 auth 回调先于 RenderTask ready）
    // 关闭时由 g_accept_render_events 统一控制 Shutdown 阶段的渲染请求。
    if (!g_accept_render_events.load()) {
        // 仍尝试推送，确保至少首帧能触发 RequestRender
    }

    // 合并投递：同一时间只允许 pending 一个事件，避免连续 clear/fillRect 引发闪烁
    bool expected = false;
    if (!g_render_pending.compare_exchange_strong(expected, true)) {
        return true;
    }

    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_USEREVENT;
    event.user.code = 1001;
    static std::atomic<int> dbg_cnt{0};
    int cur = dbg_cnt.fetch_add(1);
    if (cur < 5) {
        std::fprintf(stderr, "[PostMapRenderEvent] push code=1001 pending_reset=%d accept=%d\\n",
                     (int)g_render_pending.load(), (int)g_accept_render_events.load());
    }
    int push_ret = SDL_PushEvent(&event);
    if (push_ret != 1) {
        // 推送失败必须复位 pending，否则后续渲染事件将被永久抑制
        g_render_pending.store(false);
        return false;
    }
    return true;
}

void EnqueueMainThreadMapWork(std::function<void()> fn) {
    if (!fn) {
        return;
    }
    {
        std::lock_guard<std::mutex> lk(g_main_map_work_mtx);
        g_main_map_work_queue.push_back(std::move(fn));
    }
    (void)PostMapRenderEvent();
}

void ProcessMapRenderEvent() {
    g_render_pending.store(false);
    {
        std::deque<std::function<void()>> jobs;
        {
            std::lock_guard<std::mutex> lk(g_main_map_work_mtx);
            jobs.swap(g_main_map_work_queue);
        }
        for (auto& job : jobs) {
            if (job) {
                job();
            }
        }
    }
    if (ShouldDispatchMapRequestRender()) {
        static std::atomic<int> dbg_cnt2{0};
        int cur2 = dbg_cnt2.fetch_add(1);
        if (cur2 < 20) {
            std::fprintf(stderr, "[ProcessMapRenderEvent][dbg] RequestRender fire\\n");
        }
        g_map.RequestRender();
    }

    // 通知所有等待同步渲染完成的线程
    std::deque<std::shared_ptr<std::promise<void>>> waiters;
    {
        std::lock_guard<std::mutex> lk(g_render_sync_mtx);
        waiters.swap(g_render_sync_waiters);
    }
    for (auto& p : waiters) {
        if (p) p->set_value();
    }
}

void ResetMapRenderPending() {
    g_render_pending.store(false);
}

void RequestRenderOnMainThreadSync() {
    if (!g_accept_render_events.load()) {
        return;
    }

    auto p = std::make_shared<std::promise<void>>();
    auto fut = p->get_future();
    {
        std::lock_guard<std::mutex> lk(g_render_sync_mtx);
        g_render_sync_waiters.emplace_back(p);
    }

    // 只投递一次 SDL 事件，让主线程在下一次轮询中执行 RequestRender
    bool expected = false;
    if (g_render_pending.compare_exchange_strong(expected, true)) {
        SDL_Event event;
        SDL_zero(event);
        event.type = SDL_USEREVENT;
        event.user.code = 1001;
        (void)SDL_PushEvent(&event);
    }

    // 等待主线程执行完 RequestRender
    fut.wait();
}

bool OnMapTouchDown(float x, float y) {
    return g_map.OnTouchDown(x, y);
}

bool OnMapTouchMove(float x, float y) {
    return g_map.OnTouchMove(x, y);
}

bool OnMapTouchUp(float x, float y) {
    return g_map.OnTouchUp(x, y);
}

bool OnMapRotationStart(float rotateAngle, bool direction) {
    return g_map.OnRotationStart(rotateAngle, direction);
}

bool OnMapRotation(float rotateAngle, bool direction) {
    return g_map.OnRotation(rotateAngle, direction);
}

bool OnMapRotationEnd(float rotateAngle, bool direction) {
    return g_map.OnRotationEnd(rotateAngle, direction);
}

bool IsMapReady() {
    return g_map.IsReady();
}

std::string GetMapStatus() {
    return g_map.LastStatus();
}

bool RunMapDemoById(int demo_id) {
    StopRouteNaviDemo();    // 切换 demo 会重建地图：先移除红绿灯图层、作废回放
    if (demo_id != static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI)) {
        StopWalkingRouteNavi();
    }
    if (demo_id != static_cast<int>(MapRuntime::DemoId::MULTI_MAP)) {
        ShutdownMultiMapDemo();
    }
    SetActiveDemoId(demo_id);
    if (demo_id == static_cast<int>(MapRuntime::DemoId::DEFAULT_MAP)) {
        return g_map.RunDemo(MapRuntime::DemoId::DEFAULT_MAP);
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::DRAW_MARKER)) {
        return g_map.RunDemo(MapRuntime::DemoId::DRAW_MARKER);
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD)) {
        g_route.EnterDemo();
        return g_map.RunDemo(MapRuntime::DemoId::ROUTE_TILE_DOWNLOAD);
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::WALKING_ROUTE_NAVI)) {
        return g_map.RunDemo(MapRuntime::DemoId::WALKING_ROUTE_NAVI);
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::OFFLINE_DOWNLOAD)) {
        g_offline.EnterDemo();
        return g_map.RunDemo(MapRuntime::DemoId::OFFLINE_DOWNLOAD);
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::ROUTE_SEARCH)) {
        g_route_search.EnterDemo();
        return true;
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::POI_SEARCH)) {
        g_poi_search.EnterDemo();
        return true;
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::GEOCODE_SEARCH)) {
        g_geocode_search.EnterDemo();
        return true;
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::REVERSE_GEOCODE)) {
        g_reverse_geocode.EnterDemo();
        return g_map.RunDemo(MapRuntime::DemoId::REVERSE_GEOCODE);
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::MULTI_MAP)) {
        return true;
    }
    if (demo_id == static_cast<int>(MapRuntime::DemoId::MECP_DEMO)) {
        g_mecp.EnterDemo();
        return true;
    }
    return false;
}

void ToggleWalkingRouteNaviPause() {
    g_map.ToggleWalkingRouteNaviPause();
}

bool IsWalkingRouteNaviPaused() {
    return g_map.IsWalkingRouteNaviPaused();
}

void StopWalkingRouteNavi() {
    g_map.StopWalkingRouteNavi();
}

MapRuntime::WalkingRouteNaviState GetWalkingRouteNaviState() {
    return g_map.GetWalkingRouteNaviState();
}

void StartWalkingRouteNavi() {
    g_map.StartWalkingRouteNavi();
}

void StartWalkingRouteNaviWithTrack() {
    g_map.StartWalkingRouteNaviWithTrack();
}

void SetNaviSimPointIntervalM(double interval_m) {
    g_map.SetNaviSimPointIntervalM(interval_m);
}

double GetNaviSimPointIntervalM() {
    return g_map.GetNaviSimPointIntervalM();
}

void MapZoomIn() {
    g_map.ZoomIn();
}

void MapZoomOut() {
    g_map.ZoomOut();
}

void MapRotateBy(double degrees) {
    g_map.RotateBy(degrees);
}

void MapSetRotationAngle(double degrees) {
    g_map.SetRotationAngle(degrees);
}

double GetMapRotationAngle() {
    return g_map.GetRotationAngle();
}

void MapSetZoomLevel(float zoom) {
    g_map.SetZoomLevel(zoom);
}

void MapSetCenterPoint(double lng, double lat) {
    g_map.SetCenterPoint(lng, lat);
}

bool MapGetCenterPoint(double& lng, double& lat) {
    return g_map.GetCenterPoint(lng, lat);
}

float GetMapZoomLevel() {
    return g_map.GetZoomLevel();
}

void MapSetStyle(int theme_id) {
    g_map.SetMapStyle(theme_id);
}

void MapSetStylePath(const std::string& style_path) {
    g_map.SetMapStylePath(style_path);
}

void MapShowScaleControl(bool isShow) {
    g_map.ShowScaleControl(isShow);
}

/**
 * 获取当前激活的 Demo ID
 *
 * @return 当前激活的 Demo ID（原子读取，线程安全）
 */
int GetActiveDemoId() {
    return g_active_demo_id.load();
}

void SetActiveDemoId(int demo_id) {
    g_active_demo_id.store(demo_id);
}

void RefreshOfflineDownloadData() {
    g_offline.RefreshCities();
}

bool StartOfflineDownloadByCityName(const char* city_name) {
    if (!city_name) {
        return false;
    }
    return g_offline.StartDownload(city_name);
}

bool DeleteOfflineCityPackageByCityName(const char* city_name) {
    if (!city_name) {
        return false;
    }
    return g_offline.DeleteCityPackage(city_name);
}

OfflineRuntimeSnapshot GetOfflineDownloadSnapshot() {
    return g_offline.Snapshot();
}



void EnterRouteTileDownloadDemo() {
    g_route.EnterDemo();
}

void SetRouteTileDownloadPath(const char* route_path) {
    if (!route_path) {
        return;
    }
    g_route.SetRoutePath(route_path);
}

bool StartRouteTileDownload() {
    return g_route.StartDownload();
}

bool CancelRouteTileDownload() {
    return g_route.CancelDownload();
}

bool DeleteRouteTileData() {
    return g_route.DeleteRouteData();
}

RouteTileRuntimeSnapshot GetRouteTileDownloadSnapshot() {
    return g_route.Snapshot();
}

RouteSearchRuntimeSnapshot GetRouteSearchSnapshot() {
    return g_route_search.Snapshot();
}

void RunRouteSearchWalking() {
    auto snap = g_route_search.Snapshot();
    if (snap.route_from.empty()) {
        double lng = 0.0, lat = 0.0;
        g_map.GetCenterPoint(lng, lat);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.6f,%.6f", lat, lng);
        g_route_search.SetRouteFrom(buf);
    }
    g_route_search.RunRouteWalkingSearch();
}

void RunRouteSearchRiding() {
    auto snap = g_route_search.Snapshot();
    if (snap.ride_route_from.empty()) {
        double lng = 0.0, lat = 0.0;
        g_map.GetCenterPoint(lng, lat);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.6f,%.6f", lat, lng);
        g_route_search.SetRideRouteFrom(buf);
    }
    g_route_search.RunRouteRidingSearch();
}

void RunRouteSearchTransit() {
    auto snap = g_route_search.Snapshot();
    if (snap.transit_route_from.empty()) {
        double lng = 0.0, lat = 0.0;
        g_map.GetCenterPoint(lng, lat);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.6f,%.6f", lat, lng);
        g_route_search.SetTransitRouteFrom(buf);
    }
    g_route_search.RunRouteTransitSearch();
}

void RunRouteSearchMotorcycle() {
    auto snap = g_route_search.Snapshot();
    if (snap.moto_route_from.empty()) {
        double lng = 0.0, lat = 0.0;
        g_map.GetCenterPoint(lng, lat);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.6f,%.6f", lat, lng);
        g_route_search.SetMotoRouteFrom(buf);
    }
    g_route_search.RunRouteMotorcycleSearch();
}

void SetRouteSearchFrom(const char* s) {
    if (s) g_route_search.SetRouteFrom(s);
}

void SetRouteSearchTo(const char* s) {
    if (s) g_route_search.SetRouteTo(s);
}

void SetRouteSearchRideFrom(const char* s) {
    if (s) g_route_search.SetRideRouteFrom(s);
}

void SetRouteSearchRideTo(const char* s) {
    if (s) g_route_search.SetRideRouteTo(s);
}

void SetRouteSearchTransitCity(const char* s) {
    if (s) g_route_search.SetTransitCity(s);
}

void SetRouteSearchTransitFrom(const char* s) {
    if (s) g_route_search.SetTransitRouteFrom(s);
}

void SetRouteSearchTransitTo(const char* s) {
    if (s) g_route_search.SetTransitRouteTo(s);
}

void SetRouteSearchMotoFrom(const char* s) {
    if (s) g_route_search.SetMotoRouteFrom(s);
}

void SetRouteSearchMotoTo(const char* s) {
    if (s) g_route_search.SetMotoRouteTo(s);
}

void SetRouteSearchDashed(bool dashed) {
    g_route_search.SetRouteDashed(dashed);
}

PoiSearchRuntimeSnapshot GetPoiSearchSnapshot() {
    return g_poi_search.Snapshot();
}

void RunPoiSearchNearby() {
    auto snap = g_poi_search.Snapshot();
    if (snap.poi_center.empty()) {
        double lng = 0.0, lat = 0.0;
        g_map.GetCenterPoint(lng, lat);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.6f,%.6f", lat, lng);
        g_poi_search.SetPoiCenter(buf);
    }
    g_poi_search.RunPoiNearbySearch();
}

void SetPoiSearchKeyword(const char* s) {
    if (s) g_poi_search.SetPoiKeyword(s);
}

void SetPoiSearchCenter(const char* s) {
    if (s) g_poi_search.SetPoiCenter(s);
}

void SetPoiSearchRadius(const char* s) {
    if (s) g_poi_search.SetPoiRadius(s);
}

void SelectPoiSearchResult(int index) {
    g_poi_search.SelectResult(index);
}

GeoCodeSearchRuntimeSnapshot GetGeocodeSearchSnapshot() {
    return g_geocode_search.Snapshot();
}

void RunGeocodeSearch() {
    g_geocode_search.RunGeoCodeSearch();
}

void SetGeocodeSearchKeyword(const char* s) {
    if (s) g_geocode_search.SetKeyword(s);
}

void SetGeocodeSearchCity(const char* s) {
    if (s) g_geocode_search.SetCity(s);
}

void SelectGeocodeSearchResult(int index) {
    g_geocode_search.SelectResult(index);
}

bool MapEnsureReinitialized() {
    return g_map.EnsureMapReinitialized();
}

bool MapEnsureDemoOverlayLayerAndPolyline() {
    return g_map.EnsureDemoOverlayLayerAndPolyline();
}

#if ENABLE_MAPSDK
baidu::rtos_map::view::MapViewHandle GetActiveMapHandle() {
    return g_map.GetMapHandle();
}
#endif

void EnterReverseGeocodeDemo() {
    g_reverse_geocode.EnterDemo();
}

void RequestReverseGeocodeSearch(double latitude, double longitude) {
    g_reverse_geocode.RequestSearch(latitude, longitude);
}

ReverseGeocodeRuntimeSnapshot GetReverseGeocodeSnapshot() {
    return g_reverse_geocode.Snapshot();
}

void EnterMecpDemo() {
    g_mecp.EnterDemo();
}

MecpRuntimeSnapshot GetMecpSnapshot() {
    return g_mecp.Snapshot();
}

void MecpInit() {
    g_mecp.Init();
}

void MecpUninit() {
    g_mecp.Uninit();
}

void MecpUpdateConfig(bool encrypt_enable, const std::string& custom_key) {
    g_mecp.UpdateConfig(encrypt_enable, custom_key);
}

void MecpRequestData(double lat, double lng, int coord_type, int place_type) {
    g_mecp.RequestData(lat, lng, coord_type, place_type);
}

void MecpUpdateRequestRadius(int radius) {
    g_mecp.UpdateRequestRadius(radius);
}

void MecpQueryData() {
    g_mecp.QueryData();
}

void MecpDeleteSelected() {
    g_mecp.DeleteSelected();
}

void MecpRecognize(double lat, double lng, int coord_type, int place_type,
                   int restrict_recognize_radius, int restrict_poi_radius) {
    g_mecp.Recognize(lat, lng, coord_type, place_type,
                     restrict_recognize_radius, restrict_poi_radius);
}

void MecpSelectDataset(int index) {
    g_mecp.SelectDataset(index);
}

void MecpPickupAoiList(double lat, double lng, int coord_type, int radius, int place_type) {
    g_mecp.PickupAoiList(lat, lng, coord_type, radius, place_type);
}
void MecpPickupAoiByUid(const std::string& uid) {
    g_mecp.PickupAoiByUid(uid);
}
void MecpRecognizeByAoiUid(double lat, double lng, int coord_type, const std::string& uid) {
    g_mecp.RecognizeByAoiUid(lat, lng, coord_type, uid);
}
MecpRuntimeSnapshot::PickupResult MecpGetPickupResult() {
    return g_mecp.Snapshot().last_pickup_result;
}
bool MecpIsInitialized() {
    return g_mecp.Snapshot().initialized;
}

void ShutdownMapAppRuntime() {
    g_accept_render_events.store(false);

    {
        std::lock_guard<std::mutex> lk(g_main_map_work_mtx);
        g_main_map_work_queue.clear();
    }

    // 退出时释放所有等待中的同步渲染请求，避免线程永久等待
    std::deque<std::shared_ptr<std::promise<void>>> waiters;
    {
        std::lock_guard<std::mutex> lk(g_render_sync_mtx);
        waiters.swap(g_render_sync_waiters);
    }
    for (auto& p : waiters) {
        if (p) p->set_value();
    }
    g_render_pending.store(false);

    g_map.Shutdown();
}
