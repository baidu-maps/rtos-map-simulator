#include "route_tile_runtime.h"

#include <algorithm>
#include <filesystem>

#if ENABLE_MAPSDK
#include "base/base_api.h"
#include "freertos_app.h"
#include "view/map_view_api.h"
#endif

namespace baidu::rtos_map::base::app {
std::string getAppCachePath();
}

namespace {
constexpr const char* kDefaultRouteFile = "geoTest-0.geojson";
constexpr int kMaxLogLines = 200;

std::string NormalizeRouteFileName(const std::string& routeFile) {
    if (routeFile.empty()) {
        return routeFile;
    }
    return std::filesystem::path(routeFile).filename().string();
}

bool IsValidRouteFileName(const std::string& routeFile) {
    if (routeFile.empty()) {
        return false;
    }
    if (routeFile.find('/') != std::string::npos || routeFile.find('\\') != std::string::npos) {
        return false;
    }
    return true;
}

#if ENABLE_MAPSDK
std::string BuildRouteGeoJsonDir() {
    return baidu::rtos_map::base::BaseApi::GetInstance()->GetAppCachePath() + "/route";
}

std::string BuildRouteGeoJsonPath(const std::string& routeFile) {
    return BuildRouteGeoJsonDir() + "/" + routeFile;
}

class ScopedRouteWorkingDir {
public:
    explicit ScopedRouteWorkingDir(const std::string& route_dir) {
        previous_dir_ = std::filesystem::current_path().string();
        std::filesystem::current_path(route_dir);
    }

    ~ScopedRouteWorkingDir() {
        if (!previous_dir_.empty()) {
            std::error_code ec;
            std::filesystem::current_path(previous_dir_, ec);
        }
    }

private:
    std::string previous_dir_;
};
#endif
}

void RouteTileRuntime::EnterDemo() {
    std::lock_guard<std::mutex> lk(mu_);
    if (snapshot_.route_path.empty()) {
        snapshot_.route_path = kDefaultRouteFile;
    } else {
        snapshot_.route_path = NormalizeRouteFileName(snapshot_.route_path);
    }
    snapshot_.status_text = "route tile demo ready";
}

void RouteTileRuntime::SetRoutePath(const std::string& route_path) {
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.route_path = NormalizeRouteFileName(route_path);
}

void RouteTileRuntime::AppendLogLocked(const std::string& line) {
    if (line.empty()) {
        return;
    }
    snapshot_.log_lines.push_back(line);
    if (static_cast<int>(snapshot_.log_lines.size()) > kMaxLogLines) {
        const int overflow = static_cast<int>(snapshot_.log_lines.size()) - kMaxLogLines;
        snapshot_.log_lines.erase(snapshot_.log_lines.begin(), snapshot_.log_lines.begin() + overflow);
    }
}

bool RouteTileRuntime::StartDownload() {
#if ENABLE_MAPSDK
    using namespace baidu::rtos_map::view;
    const auto mapHandle = GetActiveMapHandle();
    std::string routeFile;
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (!MapViewApi::Exists(mapHandle)) {
            snapshot_.status_text = "download failed: no active map view";
            AppendLogLocked(snapshot_.status_text);
            return false;
        }
        routeFile = NormalizeRouteFileName(snapshot_.route_path);
        snapshot_.route_path = routeFile;
        if (!IsValidRouteFileName(routeFile)) {
            snapshot_.status_text = "download failed: invalid route file name";
            return false;
        }
        snapshot_.status_text = "downloading: " + routeFile;
        snapshot_.progress_percent = 0;
        snapshot_.is_completed = false;
        snapshot_.success_count = 0;
        snapshot_.failure_count = 0;
        snapshot_.total_count = 0;
        snapshot_.completed_count = 0;
        snapshot_.log_lines.clear();
        const std::string routeGeoJsonPath = BuildRouteGeoJsonPath(routeFile);
        AppendLogLocked("route geojson: " + routeGeoJsonPath);
        if (!std::filesystem::exists(routeGeoJsonPath)) {
            snapshot_.status_text = "download failed: route geojson not found";
            AppendLogLocked(snapshot_.status_text);
            return false;
        }
        AppendLogLocked("route cwd: " + BuildRouteGeoJsonDir());
        AppendLogLocked("start download: " + routeFile);
    }

    ScopedRouteWorkingDir route_working_dir(BuildRouteGeoJsonDir());
    MapViewApi::LoadRouteMapData(mapHandle, routeFile, [this](const TilePreloadResponse& response) {
        std::lock_guard<std::mutex> lk(mu_);
        snapshot_.progress_percent = response.progressPercent;
        snapshot_.is_completed = response.isCompleted;
        snapshot_.success_count = response.successCount;
        snapshot_.failure_count = response.failureCount;
        snapshot_.total_count = response.totalCount;
        snapshot_.completed_count = response.completedCount;
        if (response.progressPercent == -1) {
            snapshot_.status_text = "download rejected: tile count exceeds limit";
            AppendLogLocked(snapshot_.status_text);
            return;
        }
        if (response.isCompleted && response.progressPercent == 100 && response.totalCount == 0 &&
            response.completedCount == 0 && response.tiles.empty()) {
            snapshot_.status_text = "download skipped: tile manifest already exists";
            AppendLogLocked(snapshot_.status_text);
            AppendLogLocked("delete route tiles first to re-download");
            return;
        }
        for (const auto& tile : response.tiles) {
            if (!tile) {
                continue;
            }
            AppendLogLocked(tile->tileInfo + " [" + tile->dataSource + "]");
        }
        if (response.isCompleted) {
            snapshot_.status_text = "download completed: success=" + std::to_string(response.successCount) +
                ", failure=" + std::to_string(response.failureCount);
            AppendLogLocked(snapshot_.status_text);
        } else {
            snapshot_.status_text = "downloading: " + std::to_string(response.completedCount) + "/" +
                std::to_string(response.totalCount) + " (" + std::to_string(response.progressPercent) + "%)";
        }
    });
    return true;
#else
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.status_text = "mapsdk disabled";
    return false;
#endif
}

bool RouteTileRuntime::CancelDownload() {
#if ENABLE_MAPSDK
    using namespace baidu::rtos_map::view;
    const auto mapHandle = GetActiveMapHandle();
    const bool hasMapView = MapViewApi::Exists(mapHandle);
    const bool ok = hasMapView && MapViewApi::CancelMapDataDownload(mapHandle);
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.status_text = !hasMapView ? "cancel failed: no active map view"
                                      : (ok ? "download cancelled" : "cancel failed");
    AppendLogLocked(snapshot_.status_text);
    return ok;
#else
    return false;
#endif
}

bool RouteTileRuntime::DeleteRouteData() {
#if ENABLE_MAPSDK
    using namespace baidu::rtos_map::view;
    const auto mapHandle = GetActiveMapHandle();
    std::string routeFile;
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (!MapViewApi::Exists(mapHandle)) {
            snapshot_.status_text = "delete failed: no active map view";
            AppendLogLocked(snapshot_.status_text);
            return false;
        }
        routeFile = NormalizeRouteFileName(snapshot_.route_path);
        snapshot_.route_path = routeFile;
        if (!IsValidRouteFileName(routeFile)) {
            snapshot_.status_text = "delete failed: invalid route file name";
            return false;
        }
    }
    const bool ok = MapViewApi::DeleteRouteMapData(mapHandle, routeFile);
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.status_text = ok ? ("deleted route tiles: " + routeFile) : ("delete failed: " + routeFile);
    AppendLogLocked(snapshot_.status_text);
    if (ok) {
        snapshot_.log_lines.clear();
        snapshot_.is_completed = false;
        snapshot_.progress_percent = 0;
    }
    return ok;
#else
    return false;
#endif
}

RouteTileRuntimeSnapshot RouteTileRuntime::Snapshot() const {
    std::lock_guard<std::mutex> lk(mu_);
    return snapshot_;
}
