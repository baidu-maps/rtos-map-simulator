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
#include "MapCanvasImpl.h"
#include "../src/license/license_error_code.h"
#include "../src/navi/navi_api.h"
#include "../src/navi/navi_callback.h"
#include "../src/navi/navi_type.h"
#include "../src/offline/map_offline_api.h"
#include "../src/search/search_api.h"
#include "../src/view/map_component_api.h"

using namespace baidu::rtos_map;
using namespace baidu::rtos_map::auth;
using namespace baidu::rtos_map::base;
using namespace baidu::rtos_map::navi;
using namespace baidu::rtos_map::offline;
using namespace baidu::rtos_map::view;
using namespace baidu_search;

static void RunMapStateAndOverlayDemo(MapComponentApi& mapApi) {
    mapApi.setCenterPoint(VDPOINT(116.404, 39.915));
    mapApi.setZoom(15.0f);
    mapApi.zoomIn();
    mapApi.zoomOut();
    mapApi.setRotationAngle(30.0);
    mapApi.SetMapBackgroundColor(VColor(18, 18, 24, 255));
    mapApi.setViewBound(utils::geo::VRect(0, 0, 800, 480));

    const VDPOINT center = VDPOINT(116.404, 39.915);
    const VDPOINT pixel = mapApi.LatLngToScreenPixel(center);
    const VDPOINT restore = mapApi.ScreenPixelToLatLng(pixel);
    std::cout << "地图状态: alive=" << mapApi.IsComponentAlive()
              << ", centerPixel=(" << pixel.x << ", " << pixel.y << ")"
              << ", restore=(" << restore.x << ", " << restore.y << ")" << std::endl;

    const int overlayLayerId = mapApi.createLayer(LayerType::OVERLAYER, "demo_overlay_layer");
    const int markerId = mapApi.CreateMarker();
    mapApi.setMarkerPosition(markerId, VDPOINT(116.404, 39.915));
    mapApi.setMarkerSize(markerId, utils::geo::VSize(36, 36));
    mapApi.setMarkerOffset(markerId, utils::geo::VSize(18, 36));
    mapApi.setMarkerAngle(markerId, 0.0);
    mapApi.addOverlay(overlayLayerId, markerId);
    mapApi.showOverlay(markerId);

    const int polylineId = mapApi.CreatePolyline();
    std::vector<VDPOINT> routePoints = {
        VDPOINT(116.400, 39.910),
        VDPOINT(116.404, 39.915),
        VDPOINT(116.410, 39.920)
    };
    mapApi.setPolylinePoints(polylineId, routePoints);
    mapApi.setPolylineFillColor(polylineId, VColor(0, 153, 255, 220));
    mapApi.setPolylineStrokeColor(polylineId, VColor(255, 255, 255, 255));
    mapApi.setPolylineLineWidth(polylineId, 8);
    mapApi.setPolylineStrokeWidth(polylineId, 2);
    mapApi.addOverlay(overlayLayerId, polylineId);
    mapApi.showOverlay(polylineId);
    mapApi.updateLayer(overlayLayerId);

    const utils::geo::VRect polylineBounds = mapApi.getOverlayBounds(polylineId);
    std::cout << "覆盖物绘制: markerId=" << markerId
              << ", polylineId=" << polylineId
              << ", bounds=(" << polylineBounds.left << ", " << polylineBounds.top
              << ", " << polylineBounds.right << ", " << polylineBounds.bottom << ")"
              << std::endl;
}

static void RunTouchDemo(MapComponentApi& mapApi) {
    TouchEvent touchDownEvent;
    touchDownEvent.type = TouchEvent::Type::TOUCH_START;
    Touch downPoint;
    downPoint.clientX = 100;
    downPoint.clientY = 100;
    touchDownEvent.touches.push_back(downPoint);
    touchDownEvent.changedTouches.push_back(downPoint);
    mapApi.OnTouchDown(touchDownEvent);

    TouchEvent touchMoveEvent;
    touchMoveEvent.type = TouchEvent::Type::TOUCH_MOVE;
    Touch movePoint;
    movePoint.clientX = 180;
    movePoint.clientY = 160;
    touchMoveEvent.touches.push_back(movePoint);
    touchMoveEvent.changedTouches.push_back(movePoint);
    mapApi.OnTouchMove(touchMoveEvent);

    TouchEvent touchUpEvent;
    touchUpEvent.type = TouchEvent::Type::TOUCH_END;
    Touch upPoint;
    upPoint.clientX = 220;
    upPoint.clientY = 180;
    touchUpEvent.changedTouches.push_back(upPoint);
    mapApi.OnTouchUp(touchUpEvent);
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
    offlineApi->RegisterDownloadProgressCallback(
        [](const std::string& cityName, MapOfflineDownloadStatus status, int progress,
           int64_t downloadedBytes, int64_t totalBytes) {
            std::cout << "离线下载回调: city=" << cityName
                      << ", status=" << static_cast<int>(status)
                      << ", progress=" << progress
                      << ", bytes=" << downloadedBytes << "/" << totalBytes << std::endl;
        });

    offlineApi->RequestVersion([](const MapOfflineGetVersionCode& code) {
        std::cout << "离线版本回调: code=" << static_cast<int>(code) << std::endl;
    });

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

static void RunRouteTileDemo(MapComponentApi& mapApi) {
    const std::string routeFile = "route.json";
    mapApi.LoadRouteMapData(routeFile, [](const TilePreloadResponse& response) {
        std::cout << "路线瓦片预加载: completed=" << response.isCompleted
                  << ", progress=" << response.progressPercent
                  << ", success=" << response.successCount
                  << ", failure=" << response.failureCount << std::endl;
    });

    const bool cancelOk = mapApi.CancelMapDataDownload();
    std::cout << "路线瓦片取消后续下载: file=" << routeFile
              << ", success=" << cancelOk << std::endl;

    const bool deleteOk = mapApi.DeleteRouteMapData(routeFile);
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

    MapComponentApi& mapApi = MapComponentApi::GetInstance();
    mapApi.MarkComponentAlive(true);
    auto baiduMapCanvas = std::make_shared<MapCanvasImpl>();
    // 这里需要传入当前平台真实的 canvas/context 对象（示例变量名 platformCanvasContext）。
    // 例如 OHOS 可先创建 UICanvasExt，再调用 baiduMapCanvas->setCanvas(canvas_)。
    void* platformCanvasContext = nullptr;
    baiduMapCanvas->setCanvas(platformCanvasContext);
    mapApi.SetCanvas(baiduMapCanvas);
    mapApi.SetUIThreadFunc([]() {
        MapComponentApi::GetInstance().RequestRender();
    });
    mapApi.InitMap();
    mapApi.RequestRender();

    RunMapStateAndOverlayDemo(mapApi);
    RunTouchDemo(mapApi);
    RunSearchAndRoutePlanDemo();
    RunOfflineDemo();
    RunRouteTileDemo(mapApi);
    RunNaviDemo();

    mapApi.MarkComponentAlive(false);
    return 0;
}
