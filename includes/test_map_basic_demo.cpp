/**
 * @file test_map_basic_demo.cpp
 * @brief 应用层接入地图 SDK 的全流程示例
 */

#include <cstring>
#include <iostream>
#include <memory>
#include <vector>

#include "../src/auth/auth_license_api.h"
#include "../src/auth/map_auth_error_code.h"
#include "../src/base/base_api.h"
#include "../src/adapter/platform/honor/canvas/MapCanvasImpl.h"
#include "../src/license/license_error_code.h"
#include "../src/navi/navi_api.h"
#include "../src/navi/navi_callback.h"
#include "../src/navi/navi_type.h"
#include "../src/offline/map_offline_api.h"
#include "../src/search/search_api.h"
#include "../src/view/map_view_api.h"

using namespace baidu::rtos_map;
using namespace baidu::rtos_map::auth;
using namespace baidu::rtos_map::base;
using namespace baidu::rtos_map::navi;
using namespace baidu::rtos_map::offline;
using namespace baidu::rtos_map::view;
using namespace baidu_search;

static void RunMapStateAndOverlayDemo(MapViewHandle h) {
    MapViewApi::setCenterPoint(h, VDPOINT(116.404, 39.915));
    MapViewApi::setZoom(h, 15.0f);
    MapViewApi::zoomIn(h);
    MapViewApi::zoomOut(h);
    MapViewApi::setRotationAngle(h, 30.0);
    MapViewApi::SetMapBackgroundColor(h, VColor(18, 18, 24, 255));
    MapViewApi::setViewBound(h, utils::geo::VRect(0, 0, 800, 480));

    const VDPOINT center = VDPOINT(116.404, 39.915);
    const VDPOINT pixel = MapViewApi::LatLngToScreenPixel(h, center);
    const VDPOINT restore = MapViewApi::ScreenPixelToLatLng(h, pixel);
    std::cout << "地图状态: alive=" << MapViewApi::Exists(h)
              << ", centerPixel=(" << pixel.x << ", " << pixel.y << ")"
              << ", restore=(" << restore.x << ", " << restore.y << ")" << std::endl;

    const int overlayLayerId = MapViewApi::createLayer(h, LayerType::OVERLAYER, "demo_overlay_layer");
    const int markerId = MapViewApi::CreateMarker(h);
    MapViewApi::setMarkerPosition(h, markerId, VDPOINT(116.404, 39.915));
    MapViewApi::setMarkerSize(h, markerId, utils::geo::VSize(36, 36));
    MapViewApi::setMarkerOffset(h, markerId, utils::geo::VSize(18, 36));
    MapViewApi::setMarkerAngle(h, markerId, 0.0);
    MapViewApi::addOverlay(h, overlayLayerId, markerId);
    MapViewApi::showOverlay(h, markerId);

    const int polylineId = MapViewApi::CreatePolyline(h);
    std::vector<VDPOINT> routePoints = {
        VDPOINT(116.400, 39.910),
        VDPOINT(116.404, 39.915),
        VDPOINT(116.410, 39.920)
    };
    MapViewApi::setPolylinePoints(h, polylineId, routePoints);
    MapViewApi::setPolylineFillColor(h, polylineId, VColor(0, 153, 255, 220));
    MapViewApi::setPolylineStrokeColor(h, polylineId, VColor(255, 255, 255, 255));
    MapViewApi::setPolylineLineWidth(h, polylineId, 8);
    MapViewApi::setPolylineStrokeWidth(h, polylineId, 2);
    MapViewApi::addOverlay(h, overlayLayerId, polylineId);
    MapViewApi::showOverlay(h, polylineId);
    MapViewApi::updateLayer(h, overlayLayerId);

    const utils::geo::VRect polylineBounds = MapViewApi::getOverlayBounds(h, polylineId);
    std::cout << "覆盖物绘制: markerId=" << markerId
              << ", polylineId=" << polylineId
              << ", bounds=(" << polylineBounds.left << ", " << polylineBounds.top
              << ", " << polylineBounds.right << ", " << polylineBounds.bottom << ")"
              << std::endl;
}

static void RunTouchDemo(MapViewHandle h) {
    TouchEvent touchDownEvent;
    touchDownEvent.type = TouchEvent::Type::TOUCH_START;
    Touch downPoint;
    downPoint.clientX = 100;
    downPoint.clientY = 100;
    touchDownEvent.touches.push_back(downPoint);
    touchDownEvent.changedTouches.push_back(downPoint);
    MapViewApi::OnTouchDown(h, touchDownEvent);

    TouchEvent touchMoveEvent;
    touchMoveEvent.type = TouchEvent::Type::TOUCH_MOVE;
    Touch movePoint;
    movePoint.clientX = 180;
    movePoint.clientY = 160;
    touchMoveEvent.touches.push_back(movePoint);
    touchMoveEvent.changedTouches.push_back(movePoint);
    MapViewApi::OnTouchMove(h, touchMoveEvent);

    TouchEvent touchUpEvent;
    touchUpEvent.type = TouchEvent::Type::TOUCH_END;
    Touch upPoint;
    upPoint.clientX = 220;
    upPoint.clientY = 180;
    touchUpEvent.changedTouches.push_back(upPoint);
    MapViewApi::OnTouchUp(h, touchUpEvent);
}

static void RunSearchAndRoutePlanDemo() {
    SearchApi& searchApi = SearchApi::GetInstance();

    PoiCitySearchOption poiOption;
    poiOption.city = "北京";
    poiOption.keyword = "地铁站";
    poiOption.isCityLimit = true;
    poiOption.scope = POI_SEARCH_SCOPE_TYPE::DETAIL_INFORMATION;
    poiOption.pageIndex = 0;
    poiOption.pageSize = 10;
    searchApi.PoiCitySearch(poiOption,
        [](void*, PoiSearchResult* result, SEARCH_ERROR_CODE code, const std::string&) {
            const size_t count = (result == nullptr) ? 0 : result->poiInfoList.size();
            std::cout << "搜索调用: code=" << static_cast<int>(code)
                      << ", poiCount=" << count << std::endl;
        });

    WalkingSearchOption walkOption;
    walkOption.from.pt = Coordinate(39.915, 116.404);
    walkOption.from.cityName = "北京";
    walkOption.to.pt = Coordinate(39.99466, 116.502966);
    walkOption.to.cityName = "北京";
    searchApi.RouteWalkingSearch(walkOption,
        [](void*, WalkingSearchResult* result, SEARCH_ERROR_CODE code, const std::string&) {
            const size_t routeCount = (result == nullptr) ? 0 : result->routes.size();
            std::cout << "路径规划调用(步行): code=" << static_cast<int>(code)
                      << ", routeCount=" << routeCount << std::endl;
        });
}

static void RunOfflineDemo() {
    MapOfflineApi* offlineApi = MapOfflineApi::GetInstance();
    offlineApi->RegisterRequestVersionCallback([](const MapOfflineGetVersionCode& code) {
        std::cout << "离线版本回调: code=" << static_cast<int>(code) << std::endl;
    });
    offlineApi->RegisterDownloadProgressCallback(
        [](const std::string& cityName, MapOfflineDownloadStatus status, int progress,
           int64_t downloadedBytes, int64_t totalBytes) {
            std::cout << "离线下载回调: city=" << cityName
                      << ", status=" << static_cast<int>(status)
                      << ", progress=" << progress
                      << ", bytes=" << downloadedBytes << "/" << totalBytes << std::endl;
        });

    offlineApi->RequestVersion();

    std::vector<OfflineCityInfo> downloadableCities;
    std::vector<OfflineCityInfo> downloadedCities;
    offlineApi->GetDownloadableCityList(downloadableCities);
    offlineApi->GetDownloadedCityList(downloadedCities);
    std::cout << "离线模块: downloadableCount=" << downloadableCities.size()
              << ", downloadedCount=" << downloadedCities.size() << std::endl;

    std::vector<std::string> queryCities = {"北京", "上海"};
    std::vector<OfflineCityInfo> cityInfos;
    offlineApi->GetOfflineCityInfo(queryCities, cityInfos);
    std::cout << "离线信息查询: matchedCount=" << cityInfos.size() << std::endl;

    const std::string targetCityName =
        downloadableCities.empty() ? "北京" : downloadableCities.front().name;
    const int startCode = offlineApi->StartDownloadByCityName(targetCityName);
    std::cout << "离线下载启动: city=" << targetCityName
              << ", startCode=" << startCode << std::endl;

    offlineApi->GetOfflineCityInfoByCurrentLocation(
        [](bool success, const OfflineCityInfo& cityInfo) {
            if (!success) {
                std::cout << "当前位置未匹配到可下载离线城市" << std::endl;
                return;
            }
            std::cout << "当前位置可下载城市: id=" << cityInfo.id
                      << ", name=" << cityInfo.name
                      << ", size=" << cityInfo.size << std::endl;
        });
}

static void RunRouteTileDemo(MapViewHandle h) {
    const std::string routeFile = "route.json";
    MapViewApi::LoadRouteMapData(h, routeFile, [](const TilePreloadResponse& response) {
        std::cout << "路线瓦片预加载: completed=" << response.isCompleted
                  << ", progress=" << response.progressPercent
                  << ", success=" << response.successCount
                  << ", failure=" << response.failureCount << std::endl;
    });

    const bool cancelOk = MapViewApi::CancelMapDataDownload(h);
    std::cout << "路线瓦片取消后续下载: file=" << routeFile
              << ", success=" << cancelOk << std::endl;

    const bool deleteOk = MapViewApi::DeleteRouteMapData(h, routeFile);
    std::cout << "路线瓦片删除: file=" << routeFile
              << ", success=" << deleteOk << std::endl;
}

static void RunNaviDemo() {
    NaviApi* naviApi = NaviApi::GetInstance();
    naviApi->RegisterGuideInfoCallback([](NaviType type, const std::string& guideInfo) {
        std::cout << "导航诱导: type=" << static_cast<int>(type)
                  << ", info=" << guideInfo << std::endl;
    });
    naviApi->RegisterYawingCallback([](NaviType type, NaviYawingStatus yawingStatus) {
        std::cout << "偏航状态: type=" << static_cast<int>(type)
                  << ", status=" << static_cast<int>(yawingStatus) << std::endl;
    });
    naviApi->RegisterRemainDistanceCallback([](NaviType type, int remainDistance) {
        std::cout << "剩余距离: type=" << static_cast<int>(type)
                  << ", meters=" << remainDistance << std::endl;
    });
    naviApi->RegisterRemainTimeCallback([](NaviType type, int remainTime) {
        std::cout << "剩余时间: type=" << static_cast<int>(type)
                  << ", seconds=" << remainTime << std::endl;
    });
    naviApi->RegisterTrackCallback(
        [](NaviType type, int stepIndex, const std::string& currentLocation,
           const std::string& nextPointOnStep, const std::string& routeInfo) {
            std::cout << "轨迹回调: type=" << static_cast<int>(type)
                      << ", stepIndex=" << stepIndex
                      << ", currentLocation=" << currentLocation
                      << ", nextPointOnStep=" << nextPointOnStep
                      << ", routeInfo=" << routeInfo << std::endl;
        });

    naviApi->Init("route.json", [](bool initSuccess) {
        std::cout << "导航初始化结果: " << (initSuccess ? "成功" : "失败") << std::endl;
    });
    naviApi->UpdateRoute("new_route.json", [](bool updateSuccess) {
        std::cout << "导航路线更新结果: " << (updateSuccess ? "成功" : "失败") << std::endl;
    });
    naviApi->SetNaviType(NaviType::WALKING);
    naviApi->StartNavi();
    // 当 SDK 内部 LocationCallbacks / CompassCallbacks 已自动注册生效时，应用侧只需持续喂入传感器数据。
    naviApi->UpdateCompass(45.0f);

    // 持续喂入定位点（示例为模拟数据）。
    location::Location location(39.915, 116.404);
    location.setTime(1234567890);
    location.setDirection(45.0);
    location.setSpeed(1.2);
    naviApi->UpdateLocation(location);

    std::cout << "导航状态: status=" << static_cast<int>(naviApi->GetNaviStatus())
              << ", type=" << static_cast<int>(naviApi->GetNaviType()) << std::endl;
    naviApi->ExitNavi();
}

int main() {
    BaseApi* baseApi = BaseApi::GetInstance();
    baseApi->SetPackageName("your_package_name");
    std::cout << "cachePath=" << baseApi->GetAppCachePath()
              << ", mapVersion=" << baseApi->GetMapVersion() << std::endl;

    AuthLicenseApi* authApi = AuthLicenseApi::GetInstance();
    authApi->SetAk("your_ak");
    authApi->RequestLicense([](license::LicenseErrorCode code) {
        std::cout << "license回调: code=" << static_cast<int>(code) << std::endl;
    });
    authApi->Authenticate([](MapAuthErrorCode code) {
        std::cout << "鉴权回调: code=" << static_cast<int>(code) << std::endl;
    });
    std::cout << "token=" << authApi->GetToken() << std::endl;

    MapViewHandle h = MapViewApi::Create();
    auto baiduMapCanvas = std::make_shared<MapCanvasImpl>();
    // 这里需要传入当前平台真实的 canvas/context 对象（示例变量名 platformCanvasContext）。
    // 例如 OHOS 可先创建 UICanvasExt，再调用 baiduMapCanvas->setCanvas(canvas_)。
    void* platformCanvasContext = nullptr;
    baiduMapCanvas->setCanvas(platformCanvasContext);
    MapViewApi::SetCanvas(h, baiduMapCanvas);
    MapViewApi::SetUIThreadFunc(h, [h]() {
        MapViewApi::RequestRender(h);
    });
    MapViewApi::InitMap(h);
    MapViewApi::RequestRender(h);

    RunMapStateAndOverlayDemo(h);
    RunTouchDemo(h);
    RunSearchAndRoutePlanDemo();
    RunOfflineDemo();
    RunRouteTileDemo(h);
    RunNaviDemo();

    MapViewApi::Destroy(h);

    // ---- 多实例地图示例 ----
    // MapViewHandle h1 = MapViewApi::Create();
    // MapViewHandle h2 = MapViewApi::Create();
    // auto canvas1 = std::make_shared<MapCanvasImpl>(); canvas1->setCanvas(ctx1);
    // auto canvas2 = std::make_shared<MapCanvasImpl>(); canvas2->setCanvas(ctx2);
    // MapViewApi::SetCanvas(h1, canvas1);
    // MapViewApi::SetCanvas(h2, canvas2);
    // MapViewApi::InitMap(h1);
    // MapViewApi::InitMap(h2);
    // MapViewApi::setCenterPoint(h1, {116.4074, 39.9042}); // 北京
    // MapViewApi::setCenterPoint(h2, {121.4737, 31.2304}); // 上海
    // MapViewApi::RequestRender(h1);
    // MapViewApi::RequestRender(h2);
    // MapViewApi::Destroy(h1);
    // MapViewApi::Destroy(h2);

    return 0;
}
