//
//  navi_api.h
//  Navi
//
//  Unified API for Navigation Module
//  Aggregates NaviEngine and NaviManager functionality into a single interface
//

#ifndef NAVI_API_H
#define NAVI_API_H

#include "navi/navi_callback.h"
#include "navi/navi_type.h"
#include "navi/location.h"
#include "map_view_api.h"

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
         * @return True if initialization request is sent, false otherwise
         */
        bool Init(const std::string& route_file, NaviInitCallback callback, MapViewHandle h = kDefaultMapViewHandle);

        /**
         * @brief Initialize navigation with multiple route files (merged in order)
         *
         * Each file path will be loaded as a Route and merged into the first one
         * in the given order via Route::mergeRoute. The merged route is then used
         * to initialize the navigation.
         *
         * @param route_files Ordered list of route file paths to merge
         * @param callback Callback for initialization result
         * @param h MapViewHandle to associate NavView with
         * @return True if initialization request is sent, false otherwise
         */
        bool Init(const std::vector<std::string>& route_files, NaviInitCallback callback, MapViewHandle h = kDefaultMapViewHandle);

        /**
         * @brief Update navigation route
         * 
         * @param route_file Route file path
         * @param callback Callback for route update result
         * @return True if update request is sent, false otherwise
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
         * @return True if update request is sent, false otherwise
         */
        bool UpdateRoute(const std::vector<std::string>& route_files, NaviUpdateRouteCallback callback);

        /**
         * @brief Exit navigation
         * @return True if exit succeeds, false otherwise
         */
        bool StartNavi();
        bool ExitNavi();

        void setNaviViewMode(NavViewMode mode);

        // ============== Location & Compass ==============

        /**
         * @brief Update current user location
         * @param location The current location
         * @return True if update succeeds, false otherwise
         */
        bool UpdateLocation(const Location& location);

        /**
         * @brief Update compass heading
         * @param compass The compass heading in degrees (0-360)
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
