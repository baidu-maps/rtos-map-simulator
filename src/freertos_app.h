#pragma once

#include <functional>
#include <string>

#if ENABLE_MAPSDK
#include "view/map_view_api.h"
#endif

#include "geocode_search_runtime.h"
#include "offline_runtime.h"
#include "poi_search_runtime.h"
#include "reverse_geocode_runtime.h"
#include "route_search_runtime.h"
#include "route_tile_runtime.h"
#include "map_runtime.h"

void SetMapCanvasContext(void* canvas_context);
void StartMapAppSchedulerAsync();
// 设置 QuickJS 启动脚本路径（须在 StartMapAppSchedulerAsync 之前调用）。
void SetMapAppScriptPath(const std::string& path);
bool PostMapRenderEvent();
void EnqueueMainThreadMapWork(std::function<void()> fn);
void ProcessMapRenderEvent();
void ResetMapRenderPending();
void RequestRenderOnMainThreadSync();
bool OnMapTouchDown(float x, float y);
bool OnMapTouchMove(float x, float y);
bool OnMapTouchUp(float x, float y);
bool OnMapRotationStart(float rotateAngle, bool direction);
bool OnMapRotation(float rotateAngle, bool direction);
bool OnMapRotationEnd(float rotateAngle, bool direction);
bool IsMapReady();
std::string GetMapStatus();
bool RunMapDemoById(int demo_id);
void ToggleWalkingRouteNaviPause();
bool IsWalkingRouteNaviPaused();
void StopWalkingRouteNavi();
MapRuntime::WalkingRouteNaviState GetWalkingRouteNaviState();
void StartWalkingRouteNavi();
void StartWalkingRouteNaviWithTrack();
void SetNaviSimPointIntervalM(double interval_m);
double GetNaviSimPointIntervalM();
void MapZoomIn();
void MapZoomOut();
void MapRotateBy(double degrees);
void MapSetRotationAngle(double degrees);
double GetMapRotationAngle();
void MapSetZoomLevel(float zoom);
void MapSetCenterPoint(double lng, double lat);
bool MapGetCenterPoint(double& lng, double& lat);
float GetMapZoomLevel();
void MapSetStyle(int theme_id);
void MapSetStylePath(const std::string& style_path);
void MapShowScaleControl(bool isShow);
int GetActiveDemoId();
void SetActiveDemoId(int demo_id);
void RefreshOfflineDownloadData();
bool StartOfflineDownloadByCityName(const char* city_name);
bool DeleteOfflineCityPackageByCityName(const char* city_name);
OfflineRuntimeSnapshot GetOfflineDownloadSnapshot();
void EnterRouteTileDownloadDemo();
void SetRouteTileDownloadPath(const char* route_path);
bool StartRouteTileDownload();
bool CancelRouteTileDownload();
bool DeleteRouteTileData();
RouteTileRuntimeSnapshot GetRouteTileDownloadSnapshot();
void EnterReverseGeocodeDemo();
void RequestReverseGeocodeSearch(double latitude, double longitude);
ReverseGeocodeRuntimeSnapshot GetReverseGeocodeSnapshot();
void ShutdownMapAppRuntime();

// MapRuntime helpers exposed for use by RouteSearchRuntime
bool MapEnsureReinitialized();
bool MapEnsureDemoOverlayLayerAndPolyline();
#if ENABLE_MAPSDK
baidu::rtos_map::view::MapViewHandle GetActiveMapHandle();
#endif

// RouteSearch demo
RouteSearchRuntimeSnapshot GetRouteSearchSnapshot();
void RunRouteSearchWalking();
void RunRouteSearchRiding();
void RunRouteSearchTransit();
void RunRouteSearchMotorcycle();
void SetRouteSearchFrom(const char* s);
void SetRouteSearchTo(const char* s);
void SetRouteSearchRideFrom(const char* s);
void SetRouteSearchRideTo(const char* s);
void SetRouteSearchTransitCity(const char* s);
void SetRouteSearchTransitFrom(const char* s);
void SetRouteSearchTransitTo(const char* s);
void SetRouteSearchMotoFrom(const char* s);
void SetRouteSearchMotoTo(const char* s);
void SetRouteSearchDashed(bool dashed);

// PoiSearch demo
PoiSearchRuntimeSnapshot GetPoiSearchSnapshot();
void RunPoiSearchNearby();
void SetPoiSearchKeyword(const char* s);
void SetPoiSearchCenter(const char* s);
void SetPoiSearchRadius(const char* s);
void SelectPoiSearchResult(int index);

// GeocodeSearch demo
GeoCodeSearchRuntimeSnapshot GetGeocodeSearchSnapshot();
void RunGeocodeSearch();
void SetGeocodeSearchKeyword(const char* s);
void SetGeocodeSearchCity(const char* s);
void SelectGeocodeSearchResult(int index);

// Mecp demo
#include "mecp_runtime.h"
void EnterMecpDemo();
MecpRuntimeSnapshot GetMecpSnapshot();
void MecpInit();
void MecpUninit();
void MecpUpdateConfig(bool encrypt_enable, const std::string& custom_key);
void MecpRequestData(double lat, double lng, int coord_type, int place_type);
void MecpUpdateRequestRadius(int radius);
void MecpQueryData();
void MecpDeleteSelected();
void MecpRecognize(double lat, double lng, int coord_type, int place_type,
                   int restrict_recognize_radius, int restrict_poi_radius);
void MecpSelectDataset(int index);
void MecpPickupAoiList(double lat, double lng, int coord_type, int radius, int place_type);
void MecpPickupAoiByUid(const std::string& uid);
void MecpRecognizeByAoiUid(double lat, double lng, int coord_type, const std::string& uid);
MecpRuntimeSnapshot::PickupResult MecpGetPickupResult();
bool MecpIsInitialized();
