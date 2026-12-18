//
//  navi_api.h
//  Navi
//
//  Unified API for Navigation Module
//  Aggregates NaviEngine and NaviManager functionality into a single interface
//

#ifndef NAVI_API_H
#define NAVI_API_H

#include "navi_callback.h"
#include "navi_type.h"
#include "location.h"
#include "map_view_api.h"
#include "../lamp/traffic_light_type.h"
#include <string>
#include <vector>

namespace baidu::rtos_map::navi
{
    using namespace baidu::rtos_map::navi::location;
    using baidu::rtos_map::view::MapViewHandle;
    using baidu::rtos_map::view::kDefaultMapViewHandle;
    /**
     * @class NaviApi
     * @brief Unified API for navigation module
     * 
     * This class provides a single interface for all navigation functionalities,
     * aggregating functionality from NaviEngine and NaviManager.
     */
    class NaviApi
    {
    public:
        /**
         * @brief Get singleton instance of NaviApi
         */
        static NaviApi* GetInstance();

        // ============== Initialization & Lifecycle ==============

        /**
         * @brief Initialize navigation (internal initialization)
         * 
         * @return True if initialization request is sent, false otherwise
         */
        bool Init();

        /**
         * @brief Initialize navigation with route file and callback
         * 
         * @param route_file Route file path
         * @param callback Callback for initialization result
         * @return True if initialization request is sent, false otherwise。巡航中返回 false
         */
        bool Init(const std::string& route_file, NaviInitCallback callback);

        /**
         * @brief Initialize navigation with multiple route files (merged in order)
         *
         * Each file path will be loaded as a Route and merged into the first one
         * in the given order via Route::mergeRoute. The merged route is then used
         * to initialize the navigation.
         *
         * @param route_files Ordered list of route file paths to merge
         * @param callback Callback for initialization result
         * @return True if initialization request is sent, false otherwise。巡航中返回 false
         */
        bool Init(const std::vector<std::string>& route_files, NaviInitCallback callback);

        /**
         * @brief Update navigation route
         * 
         * @param route_file Route file path
         * @param callback Callback for route update result
         * @return True if update request is sent, false otherwise。巡航中返回 false
         */

        bool UpdateRoute(const std::string& route_file, NaviUpdateRouteCallback callback);

        /**
         * @brief Update navigation with multiple route files (merged in order)
         *
         * Each file path will be loaded as a Route and merged into the first one
         * in the given order via Route::mergeRoute. The merged route is then used
         * to update the navigation.
         *
         * @param route_files Ordered list of route file paths to merge
         * @param callback Callback for route update result
         * @return True if update request is sent, false otherwise。巡航中返回 false
         */
        bool UpdateRoute(const std::vector<std::string>& route_files, NaviUpdateRouteCallback callback);

        /**
         * @brief Start navigation
         * @return license 无效或巡航中返回 false
         */
        bool StartNavi();

        /**
         * @brief Exit navigation：同时停止红绿灯请求、推送一次空列表并移除红绿灯图层
         * @return True if exit succeeds, false otherwise。巡航中返回 false
         */
        bool ExitNavi();

        /**
         * @brief 设置导航视图模式。巡航中 OVERVIEW 无效（没有路线可框），NORMAL / FOLLOW / FREE 照常
         */
        void setNaviViewMode(NavViewMode mode);

        /**
         * @brief 设置 FOLLOW / NORMAL 模式下地图中心点（自车）在屏幕上的偏移
         * @param x 相对画布中心的水平偏移（像素，向右为正）
         * @param y 相对画布中心的垂直偏移（像素，向下为正），超出半屏会被截断
         * 可在 InitNaviView 前后调用；OVERVIEW 下不生效，切回 FOLLOW / NORMAL 时恢复；ExitNavi 后地图恢复居中。
         */
        void SetNaviCenterOffset(int x, int y);

        /**
         * @brief 创建导航可视化覆盖物并返回其 id。须在 Init(route) 成功或 StartCruise 成功之后、地图 h 就绪时调用。
         *        不调用则不显示任何导航覆盖物（可视化 opt-in）。巡航中只创建车标（out 中 layerId、polylineId、startMarkerId、
         *        endMarkerId 为 -1），默认 FOLLOW：地图跟车并按行驶方向旋转。id 在 ExitNavi / StopCruise 后失效。
         * @return 成功 true 并填充 out；license 无效/未加载路线且未巡航/地图未就绪/可视化关闭 返回 false。
         */
        bool InitNaviView(MapViewHandle h, NaviOverlayHandles& out);

        // ============== 红绿灯（SDK 不含红绿灯功能时 InitLampView 返回 false，回调不触发） ==============

        /**
         * @brief 创建红绿灯图层：路口灯标 + 最近路口的倒计时气泡（巡航时只画灯标）。须在 Init(route) 成功或 StartCruise 成功后调用，
         *        导航时建议顺序为 Init → InitNaviView → InitLampView → StartNavi。初始化后默认显示；
         *        导航可视化（InitNaviView）处于 OVERVIEW 时自动隐藏。ExitNavi / StopCruise 时移除，下一次须重新调用。
         *        图标资源位于 getResPath() + "mapRes/traffic_light/"。
         *        导航：StartNavi 后，只要已调用本接口或设了灯态回调即请求；巡航：StartCruise 后，只要已调用本接口即请求
         * @return license 无效、未加载路线且未巡航、地图不存在、option.scale <= 0、已在另一个地图上初始化返回 false；
         *         同一个地图重复调用返回 true 并更新 option
         */
        bool InitLampView(MapViewHandle h, const lamp::LampViewOption& option = lamp::LampViewOption());

        /**
         * @brief 设置灯态回调（单槽，替换旧回调；传空函数即取消）。只在有路线导航时触发，推送“下一个命中的红绿灯”
         *        （最多 1 个）；有灯时每秒一次，灯清空时推送一次空列表、无灯期间不重复推送。巡航不触发。
         *        在 StartNavi 之前设置即可，之后设置从设置时开始。ExitNavi 时推送一次空列表
         * @return license 无效返回 false；SDK 不含红绿灯功能时返回 true 但不会触发
         */
        bool RegisterTrafficLightCallback(const lamp::TrafficLightCallback& callback);

        // ============== 无路线巡航（SDK 不含红绿灯功能时 StartCruise 返回 false，回调不触发） ==============

        /**
         * @brief 开始无路线巡航（与导航互斥），位置与罗盘沿用 UpdateLocation / UpdateCompass。已 InitLampView 时
         *        请求前方路口的红绿灯：SDK 开启巡航长连接（平台实现 network_websocket.h）时连接超视距巡航服务，未连上、断线或鉴权失败期间
         *        改用 webapi；不支持长连接时只用 webapi。巡航中 StartNavi / ExitNavi 返回 false；需要车标时成功后调用 InitNaviView
         * @return license 无效、已加载导航路线、已在巡航返回 false
         */
        bool StartCruise();

        /**
         * @brief 停止巡航：断开长连接（状态回调 IDLE）、移除车标与红绿灯图层；不推送灯态列表；未巡航时返回 false
         */
        bool StopCruise();

        /**
         * @brief 巡航长连接状态回调（单槽，传空函数即取消）。只在 SDK 开启巡航长连接且巡航已 InitLampView 时触发；
         *        FAILED（如鉴权失败、巡航 ak 未配置）后灯态继续由 webapi 驱动，直到 StopCruise
         * @return license 无效返回 false；SDK 不含红绿灯功能时返回 true 但不会触发
         */
        bool RegisterCruiseStateCallback(const CruiseStateCallback& callback);

        // ============== Location & Compass ==============

        /**
         * @brief Update current user location
         * @param location The current location
         * @return True if update succeeds, false otherwise
         */
        bool UpdateLocation(const Location& location);

        /**
         * @brief Update compass heading
         * @param compass The compass heading in radians
         * @return True if update succeeds, false otherwise
         */
        bool UpdateCompass(float compass);

        // ============== Navigation Type & Status ==============

        /**
         * @brief Set navigation type
         * @param type The navigation type to set
         * @return True if set succeeds, false otherwise
         */
        bool SetNaviType(NaviType type);

        /**
         * @brief Get current navigation type
         * @return Current navigation type
         */
        NaviType GetNaviType() const;

        /**
         * @brief Get current navigation status
         * @return Current navigation status
         */
        NaviStatus GetNaviStatus() const;

        // ============== Callback Registration ==============

        /**
         * @brief Register guide info callback
         * 
         * The callback will be invoked when guide information updates during navigation.
         * 
         * @param callback The callback function to invoke
         * @return True if registration succeeds, false otherwise
         */
        bool RegisterGuideInfoCallback(const NaviGuideInfoCallback& callback);

        /**
         * @brief Register yawing status callback
         * 
         * The callback will be invoked when the user deviates from the route (yaws).
         * 
         * @param callback The callback function to invoke
         * @return True if registration succeeds, false otherwise
         */
        bool RegisterYawingCallback(const NaviYawingCallback& callback);

        /**
         * @brief Register remaining distance callback
         * 
         * The callback will be invoked when remaining distance updates.
         * 
         * @param callback The callback function to invoke
         * @return True if registration succeeds, false otherwise
         */
        bool RegisterRemainDistanceCallback(const NaviRemainDistanceCallback& callback);

        /**
         * @brief Register remaining time callback
         * 
         * The callback will be invoked when remaining time updates.
         * 
         * @param callback The callback function to invoke
         * @return True if registration succeeds, false otherwise
         */
        bool RegisterRemainTimeCallback(const NaviRemainTimeCallback& callback);

        /**
         * @brief Register track callback
         * 
         * The callback will be invoked when track information updates.
         * 
         * @param callback The callback function to invoke
         * @return True if registration succeeds, false otherwise
         */
        bool RegisterTrackCallback(const NaviTrackCallback& callback);

        bool RegisterArriveDestCallback(const NaviArriveDestCallback& callback);

        /**
         * @brief Register location info callback
         *
         * The callback will be invoked when location info (locDistance + locSpeed) updates.
         *
         * @param callback The callback function to invoke
         * @return True if registration succeeds, false otherwise
         */
        bool RegisterLocationInfoCallback(const NaviLocationInfoCallback& callback);

        void RegisterLocationCallbacks();

        void RegisterCompassCallbacks();

        void UnregisterCompassCallbacks();

        void UnregisterLocationCallbacks();

        /**
         * @brief 开启或关闭导航过程中的轨迹录制
         * 须在 StartNavi() 之前调用，默认不录制
         * @param enable true 开启，false 关闭
         */
        void EnableTrackRecording(bool enable);

        /**
         * @brief 获取上一次导航结束（ExitNavi）时由录制轨迹生成的返航路线文件名
         *        （相对 app cache 目录，与 routes_1.data 同格式，可直接传给 Init/UpdateRoute）。
         *        需在导航前 EnableTrackRecording(true)；轨迹点不足以成路时返回空串。
         *        由业务在导航结束后决定是否用它重新发起返航导航。
         * @return 返航路线文件名；无可用返航路线时为空串
         */
        std::string GetReturnRouteFile() const;

        /**
         * @brief 将一份离线轨迹文件转换为可导航的路线文件。
         *        轨迹文件为 JSON：{ "mode": 0|1, "points": [ { lat,lng,time,dir,alt,conf,spd,marker }, ... ] }，
         *        mode 对应 TrackMode（0 步行 / 1 骑行）；points 至少 2 个点方可成路。
         *        转换过程复用轨迹→路线内核（分段+度量+方向），生成的路线文件与
         *        routes_1.data 同格式，可直接传给 Init/UpdateRoute。
         * @param trackFile 输入轨迹文件名（相对 app cache 目录）
         * @param reverse   true 生成反向（返航）路线，false 保持原方向，默认 false
         * @return 生成的路线文件名（相对 app cache，形如 "<trackFile>.route"）；失败或点数不足时为空串
         */
        std::string ConvertTrackFileToRoute(const std::string& trackFile, bool reverse = false) const;

    private:
        /**
         * @brief Private constructor (singleton pattern)
         */
        NaviApi() = default;

        /**
         * @brief Deleted copy constructor
         */
        NaviApi(const NaviApi&) = delete;

        /**
         * @brief Deleted assignment operator
         */
        NaviApi& operator=(const NaviApi&) = delete;
    };

}  // namespace baidu::rtos_map::navi

#endif  // NAVI_API_H
