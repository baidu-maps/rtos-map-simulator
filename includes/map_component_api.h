#ifndef MAPSDK_VIEW_MAPCOMPONENTAPI_H
#define MAPSDK_VIEW_MAPCOMPONENTAPI_H

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "base/v_point.h"
#include "map/v_color.h"
#include "map/rect.h"
#include "map/view_touch_define.h"
#include "map/view_rotation_define.h"
#include "map/layer_type_define.h"
#include "map/overlay_type_define.h"
#include "map/preload_tile_type.h"
#include "CanvasContextCommonInterface.h"
#include "v_image.h"

using baidu::rtos_map::utils::geo::VSize;
using baidu::rtos_map::utils::geo::VRect;
using namespace baidu::rtos_map::image;

using namespace std;

namespace baidu::rtos_map::view
{
    /** UI 线程回调：在 UI 线程执行地图刷新等逻辑，与 BMap 中定义一致。 */
    using UIThreadFunc = std::function<void()>;
    /** 瓦片状态回调：totalCnt 为当前帧应显示瓦片数，readyCnt 为当前帧可渲染瓦片数。 */
    using TileStatusCallback = std::function<void(VInt totalCnt, VInt readyCnt)>;

    /**
     * @brief 地图组件对外门面：生命周期、画布、渲染、触摸/旋转手势、图层与覆盖物（标注/折线）、坐标与瓦片预加载等。
     * @note 使用前需保证鉴权 Token 有效；MarkComponentAlive(true) 后会懒创建内部地图实例。
     */
    class MapComponentApi
    {
    public:
        // ---- MapComponent：生命周期与渲染 ----

        /** @brief 获取单例。 */
        static MapComponentApi& GetInstance();

        /**
         * @brief 标记地图组件是否存活；为 true 时懒创建内部地图，为 false 时释放相关资源。
         * @param alive 是否保持组件存活。
         */
        void MarkComponentAlive(bool alive);

        /** @brief 当前地图组件是否处于存活状态。 */
        bool IsComponentAlive() const;

        /**
         * @brief 设置画布实现，用于位图输出与渲染目标绑定。
         */
        void SetCanvas(std::shared_ptr<CanvasContextCommonInterface> canvas);

        /**
         * @brief 主动初始化地图渲染数据（耗时操作，默认不在构造阶段执行）。
         */
        void InitMap();

        /** @brief 请求一帧渲染（可与 SetUIThreadFunc 配合在 UI 线程调用）。 */
        void RequestRender();

        // ---- 触摸手势（屏幕坐标系，见 TouchEvent） ----

        /** @brief 触摸按下。 */
        bool OnTouchDown(const TouchEvent &event);
        /** @brief 触摸移动。 */
        bool OnTouchMove(const TouchEvent &event);
        /** @brief 触摸抬起。 */
        bool OnTouchUp(const TouchEvent &event);
        /** @brief 触摸取消。 */
        bool OnTouchCancel(const TouchEvent &event);

        // ---- 双指旋转手势 ----

        /** @brief 旋转开始。 */
        bool OnRotationStart(const RotateEvent &event);
        /** @brief 旋转过程。 */
        bool OnRotation(const RotateEvent &event);
        /** @brief 旋转结束。 */
        bool OnRotationEnd(const RotateEvent &event);

        // ---- 视图与图层（MapFeature） ----

        /** 设置地图中心点。point 为经纬度：point.x = 经度(lon)，point.y = 纬度(lat)。 */
        void setCenterPoint(VDPOINT point);

        /** @brief 设置地图缩放级别。 */
        void setZoom(float zoom);
        /** @brief 获取当前缩放级别。 */
        float getZoom();
        /** @brief 设置地图视口尺寸（像素）。 */
        void SetSize(VInt width, VInt height);
        /** @brief 放大一级。 */
        void zoomIn();
        /** @brief 缩小一级。 */
        void zoomOut();

        /** @brief 设置地图视图边界。 */
        void setViewBound(VRect bounds);

        /** @brief 设置地图绕中心的旋转角（与内部 BMap 状态一致）。 */
        void setRotationAngle(double angle);

        /** @brief 设置地图背景色。 */
        void SetMapBackgroundColor(const VColor& color);

        /** @brief 刷新指定图层显示。 */
        void updateLayer(int layerId);

        /**
         * @brief 创建图层。
         * @return 图层 ID，失败时返回值由实现约定（如负数）。
         */
        int createLayer(LayerType layerType, std::string layerName);

        /** @brief 销毁图层。 */
        void destroyLayer(int layerID);

        
        LayerEventCallbackHandle registerLayerEvent(int layerID, LayerEventType eventType, LayerEventCallback callback);
        void unregisterLayerEvent(int layerID, LayerEventType eventType, LayerEventCallbackHandle handle);
        
        /**
         * @brief 创建覆盖物容器（标注/折线等类型见 OverlayType）。
         * @return 覆盖物 ID。
         */
        int createOverlay(OverlayType type);

        /** @brief 销毁覆盖物。 */
        void destroyOverlay(int id);

        /** @brief 将覆盖物加入某图层。 */
        void addOverlay(int layerId, int overlayId);

        /** @brief 从图层移除覆盖物（不销毁覆盖物对象）。 */
        void removeOverlay(int layerId, int overlayId);

        /** @brief 显示覆盖物。 */
        void showOverlay(int overlayId);

        /** @brief 隐藏覆盖物。 */
        void hideOverlay(int overlayId);

        /** @brief 查询覆盖物外包矩形（地图坐标或像素以内部实现为准）。 */
        VRect getOverlayBounds(int overlayId);

        // ---- 标注（Marker） ----

        /** @brief 创建标注覆盖物，返回 overlayId。 */
        int CreateMarker();

        /** @brief 设置标注旋转角。 */
        void setMarkerAngle(int overlayId, double angle);

        /** @brief 设置标注位置（经纬度，x=lon，y=lat）。 */
        void setMarkerPosition(int overlayId, VDPOINT point);

        /** @brief 设置标注图标资源 URI。 */
        void setMarkerIcon(int overlayId, string imgURI);

        /** @brief 设置标注图标显示尺寸。 */
        void setMarkerSize(int overlayId, VSize size);

        /** @brief 设置标注锚点偏移（相对图标）。 */
        void setMarkerOffset(int overlayId, VSize offset);

        /** @brief 使用内存位图设置标注图标。 */
        void setMarkerVImage(int overlayId, std::shared_ptr<VImage> image);

        // ---- 折线（Polyline） ----

        /** @brief 创建折线覆盖物，返回 overlayId。 */
        int CreatePolyline();

        /** @brief 设置折线顶点（经纬度点列）。 */
        void setPolylinePoints(int overlayId, std::vector<VDPOINT>& points);

        /** @brief 从 URI 加载折线点数据。 */
        void setPolylinePointsURI(int overlayId, string pointsURI);

        /** @brief 折线填充色（导航样式等场景）。 */
        void setPolylineFillColor(int overlayId, VColor fillColor);
        /** @brief 折线线宽（填充轮廓）。 */
        void setPolylineLineWidth(int overlayId, int lineWidth);
        /** @brief 折线填充端点样式（如 round 等，与实现约定一致）。 */
        void setPolylineFillLineCap(int overlayId, std::string fillLineCap);
        /** @brief 折线描边色。 */
        void setPolylineStrokeColor(int overlayId, VColor strokeColor);
        /** @brief 折线描边宽度。 */
        void setPolylineStrokeWidth(int overlayId, int strokeWidth);
        /** @brief 折线描边端点样式。 */
        void setPolylineStrokeLineCap(int overlayId, std::string lineCap);
        /** @brief 导航线「已走/前方」方向颜色。 */
        void setPolylineForwardColor(int overlayId, VColor forwardColor);
        /** @brief 导航线「未走/后方」方向颜色。 */
        void setPolylineBackwardColor(int overlayId, VColor backwardColor);
        /** @brief 是否在连接点使用 join 颜色区分。 */
        void setPolylineUseJoinColor(int overlayId, bool useJoinColor);
        /** @brief 连接点索引（与导航样式分段相关）。 */
        void setPolylineJoinIndex(int overlayId, int joinIndex);

        /**
         * @brief 设置 UI 线程回调；内部在需刷新时调用，典型实现为 RequestRender。
         */
        void SetUIThreadFunc(UIThreadFunc func);
        /**
         * @brief 注册瓦片状态回调；在渲染前回调当前帧瓦片统计。
         * @param callback 回调参数为 (totalCnt, readyCnt)。
         */
        void SetTileStatusCallback(TileStatusCallback callback);

        /** 经纬度转墨卡托。input.x = 经度(lon)，input.y = 纬度(lat)。 */
        VDPOINT LatLngToMapMercator(VDPOINT input);

        /**
         * 经纬度转相对地图中心的屏幕像素偏移（与 inputCoordType/baseCoordType 一致，内部先转 base 再投影）。
         * 返回 VDPOINT.x / .y 为相对中心点的像素偏移。
         */
        VDPOINT LatLngToScreenPixel(VDPOINT input);

        /**
         * 相对地图中心的屏幕像素偏移转经纬度（与 LatLngToScreenPixel 互逆；输出为 inputCoordType）。
         * 入参为相对中心点的像素偏移，与 LatLngToScreenPixel 返回值同含义。
         */
        VDPOINT ScreenPixelToLatLng(VDPOINT screenOffset);

        /**
         * @brief 根据路线 geojson 预加载地图瓦片（固定 zoom=18）。
         * @param routeFile 路线文件路径。
         * @param callback 预加载进度/完成回调。
         */
        void LoadRouteMapData(const std::string& routeFile, PreloadCallback callback);

        /**
         * @brief 取消当前路线瓦片下载后续批次请求（不会中断 dataEngine 已在处理中的请求）。
         * @return 是否成功发起取消。
         */
        bool CancelMapDataDownload();

        /**
         * @brief 删除指定路线关联的地图瓦片数据并释放引用。
         * @param routeFile 路线文件路径。
         * @return 删除是否成功。
         */
        bool DeleteRouteMapData(const std::string& routeFile);

        // ---- 其它 ----

        /**
         * @brief 按名称查询是否存在某扩展方法（预留/兼容上层调用约定）。
         * @param method_name 方法名字符串。
         * @return 是否支持该方法。
         */
        bool find_method(const string &method_name);
    private:
        MapComponentApi();
        ~MapComponentApi();
        MapComponentApi(const MapComponentApi&) = delete;
        MapComponentApi& operator=(const MapComponentApi&) = delete;

        // PIMPL 实现细节
        class Impl;
        std::unique_ptr<Impl> pImpl;
    };

}

#endif // MAPSDK_VIEW_MAPCOMPONENTAPI_H
