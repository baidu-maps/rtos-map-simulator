#ifndef MAPSDK_VIEW_MAPVIEWAPI_H
#define MAPSDK_VIEW_MAPVIEWAPI_H

#include <memory>
#include <functional>
#include <string>
#include <vector>
#include "base/v_point.h"
#include "map/v_color.h"
#include "map/rect.h"
#include "map/view_touch_define.h"
#include "map/view_rotation_define.h"
#include "map/layer_type_define.h"
#include "map/overlay_type_define.h"
#include "map/preload_tile_type.h"
#include "adapter/common/canvas/common/CanvasContextCommonInterface.h"
#include "map/v_image.h"

namespace baidu::rtos_map::view {
using namespace baidu::rtos_map::utils::geo;
using namespace baidu::rtos_map::image;

using MapViewHandle = int;
constexpr MapViewHandle kDefaultMapViewHandle = 1;
constexpr MapViewHandle kInvalidMapViewHandle = 0;

using UIThreadFunc = std::function<void()>;

class MapViewApi {
public:
    static MapViewHandle Create();
    static void Destroy(MapViewHandle h);
    static bool Exists(MapViewHandle h);

    static void SetCanvas(MapViewHandle h, std::shared_ptr<CanvasContextCommonInterface> canvas);
    static void InitMap(MapViewHandle h);
    static void RequestRender(MapViewHandle h);
    static void SetUIThreadFunc(MapViewHandle h, UIThreadFunc func);

    static void setCenterPoint(MapViewHandle h, VDPOINT point);
    static void setZoom(MapViewHandle h, float zoom);
    static float getZoom(MapViewHandle h);
    static void SetSize(MapViewHandle h, VInt width, VInt height);
    static void zoomIn(MapViewHandle h);
    static void zoomOut(MapViewHandle h);
    static void setViewBound(MapViewHandle h, VRect bounds);
    static void setRotationAngle(MapViewHandle h, double angle);
    static double getRotationAngle(MapViewHandle h);
    static void SetMapBackgroundColor(MapViewHandle h, const VColor& color);

    static bool OnTouchDown(MapViewHandle h, const TouchEvent& event);
    static bool OnTouchMove(MapViewHandle h, const TouchEvent& event);
    static bool OnTouchUp(MapViewHandle h, const TouchEvent& event);
    static bool OnTouchCancel(MapViewHandle h, const TouchEvent& event);
    static bool OnRotationStart(MapViewHandle h, const RotateEvent& event);
    static bool OnRotation(MapViewHandle h, const RotateEvent& event);
    static bool OnRotationEnd(MapViewHandle h, const RotateEvent& event);

    static int createLayer(MapViewHandle h, LayerType layerType, std::string layerName);
    static void destroyLayer(MapViewHandle h, int layerID);
    static void updateLayer(MapViewHandle h, int layerID);
    static void setLayerIndex(MapViewHandle h, int layerID, int layerIndex);
    static void showTileLayer(MapViewHandle h, bool isShow);
    static void showLocationLayer(MapViewHandle h, bool isShow);
    static LayerEventCallbackHandle registerLayerEvent(MapViewHandle h, int layerID, LayerEventType eventType, LayerEventCallback callback);
    static void unregisterLayerEvent(MapViewHandle h, int layerID, LayerEventType eventType, LayerEventCallbackHandle handle);

    static int createOverlay(MapViewHandle h, OverlayType type);
    static void destroyOverlay(MapViewHandle h, int id);
    static void addOverlay(MapViewHandle h, int layerId, int overlayId);
    static void removeOverlay(MapViewHandle h, int layerId, int overlayId);
    static void showOverlay(MapViewHandle h, int overlayId);
    static void hideOverlay(MapViewHandle h, int overlayId);
    static VRect getOverlayBounds(MapViewHandle h, int overlayId);

    static int CreateMarker(MapViewHandle h);
    static void setMarkerAngle(MapViewHandle h, int overlayId, double angle);
    static void setMarkerPosition(MapViewHandle h, int overlayId, VDPOINT point);
    static void setMarkerIcon(MapViewHandle h, int overlayId, std::string imgURI);
    static void setMarkerSize(MapViewHandle h, int overlayId, VSize size);
    static void setMarkerOffset(MapViewHandle h, int overlayId, VSize offset);
    static void setMarkerVImage(MapViewHandle h, int overlayId, std::shared_ptr<VImage> image);

    static int CreatePolyline(MapViewHandle h);
    static void setPolylinePoints(MapViewHandle h, int overlayId, std::vector<VDPOINT>& points);
    static void setPolylinePointsURI(MapViewHandle h, int overlayId, std::string pointsURI);
    static void setPolylineFillColor(MapViewHandle h, int overlayId, VColor fillColor);
    static void setPolylineLineWidth(MapViewHandle h, int overlayId, int lineWidth);
    static void setPolylineFillLineCap(MapViewHandle h, int overlayId, std::string fillLineCap);
    static void setPolylineStrokeColor(MapViewHandle h, int overlayId, VColor strokeColor);
    static void setPolylineStrokeWidth(MapViewHandle h, int overlayId, int strokeWidth);
    static void setPolylineStrokeLineCap(MapViewHandle h, int overlayId, std::string lineCap);
    static void setPolylineForwardColor(MapViewHandle h, int overlayId, VColor forwardColor);
    static void setPolylineBackwardColor(MapViewHandle h, int overlayId, VColor backwardColor);
    static void setPolylineUseJoinColor(MapViewHandle h, int overlayId, bool useJoinColor);
    static void setPolylineJoinIndex(MapViewHandle h, int overlayId, int joinIndex);

    static VDPOINT LatLngToMapMercator(MapViewHandle h, VDPOINT input);
    static VDPOINT LatLngToScreenPixel(MapViewHandle h, VDPOINT input);
    static VDPOINT ScreenPixelToLatLng(MapViewHandle h, VDPOINT screenOffset);

    static void LoadRouteMapData(MapViewHandle h, const std::string& routeFile, PreloadCallback callback);
    static bool CancelMapDataDownload(MapViewHandle h);
    static bool DeleteRouteMapData(MapViewHandle h, const std::string& routeFile);

    static bool SetMapStyle(MapViewHandle h, int themeId);
    static bool SetMapStyle(MapViewHandle h, const std::string& stylePath);
};

} // namespace baidu::rtos_map::view

#endif // MAPSDK_VIEW_MAPVIEWAPI_H
