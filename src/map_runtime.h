#pragma once

#include <atomic>
#include <cstddef>
#include <mutex>
#include <string>

void MarkMapMainThread();

class MapRuntime {
public:
    struct WalkingRouteNaviState {
        bool active{false};
        bool paused{false};
        bool completed{false};
        std::size_t current_index{0};
        std::size_t total_points{0};
        double progress_ratio{0.0};
        double lng{0.0};
        double lat{0.0};
        double heading{0.0};
    };

    enum class DemoId {
        DEFAULT_MAP = 0,
        GEOJSON_PATH_OVERVIEW = 1,
        DRAW_MARKER = 2,
        OFFLINE_DOWNLOAD = 3,
        ROUTE_TILE_DOWNLOAD = 4,
        WALKING_ROUTE_PLAN = 5,
        WALKING_ROUTE_NAVI_PREVIEW = 6,
        WALKING_ROUTE_NAVI = 7,
        ROUTE_SEARCH = 8,
        REVERSE_GEOCODE = 9,
        POI_SEARCH = 10,
    };

    bool Init(int width, int height);
    void RequestRender();
    bool OnTouchDown(float x, float y);
    bool OnTouchMove(float x, float y);
    bool OnTouchUp(float x, float y);
    bool OnRotationStart(float rotateDegree, bool direction);
    bool OnRotation(float rotateDegree, bool direction);
    bool OnRotationEnd(float rotateDegree, bool direction);
    bool RunDemo(DemoId demo_id);
    void ZoomIn();
    void ZoomOut();
    void RotateBy(double degrees);
    void SetRotationAngle(double degrees);
    double GetRotationAngle() const;
    void SetZoomLevel(float zoom);
    float GetZoomLevel() const;
    void SetCenterPoint(double lng, double lat);
    bool GetCenterPoint(double& lng, double& lat) const;
    void Shutdown();
    void SetCanvasContext(void* canvas_context);
    bool IsReady() const;
    std::string LastStatus() const;
    void StopWalkingRouteNavi();
    void ToggleWalkingRouteNaviPause();
    bool IsWalkingRouteNaviPaused() const;
    WalkingRouteNaviState GetWalkingRouteNaviState() const;

    bool EnsureMapReinitialized();
    bool EnsureDemoOverlayLayerAndPolyline();
    bool ApplyGeoJsonRouteFromFile(const std::string& geojson_abs_path);

private:
    bool RunDemoDefaultMap();
    bool RunDemoGeoJsonPathOverview();
    bool RunDemoWalkingRoutePlan();
    bool RunDemoWalkingRouteNaviPreview();
    bool RunDemoWalkingRouteNavi();
    bool RunDemoDrawMarker();
    bool RunDemoRouteTileDownload();
    void SetStatus(const std::string& s) {
        std::lock_guard<std::mutex> lk(status_mtx_);
        status_ = s;
    }

    void* canvas_context_{nullptr};
    std::atomic<bool> ready_{false};
    mutable std::mutex status_mtx_;
    std::string status_{"init"};
    int map_width_{0};
    int map_height_{0};
    int demo_layer_id_{-1};
    int demo_polyline_overlay_id_{-1};
    int demo_marker_overlay_id_{-1};
    double current_rotation_deg_{0.0};
    std::atomic<uint64_t> active_demo_task_id_{0};
    std::atomic<bool> walking_route_navi_paused_{false};
    mutable std::mutex walking_route_navi_state_mtx_;
    WalkingRouteNaviState walking_route_navi_state_;
};
