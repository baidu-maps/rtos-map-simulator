#include "command/map_command_server.h"

#include "app_config.h"
#include "freertos_app.h"

#include <SDL.h>
#include <SDL_image.h>
#include <atomic>
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace {
constexpr int kMapCommandEventCode = 1003;

struct MapCommandRequest;

std::atomic<bool> g_running{false};
std::thread g_server_thread;
std::string g_socket_path;
int g_server_fd = -1;
std::mutex g_server_mtx;
std::mutex g_screenshot_mtx;
MapCommandRequest* g_pending_screenshot_request = nullptr;

struct CapturedScreenshot {
    MapCommandRequest* request{nullptr};
    SDL_Surface* surface{nullptr};
    std::string path;
    std::string error;
};

CapturedScreenshot g_captured_screenshot;

enum class CommandType {
    Quit,
    Tap,
    Drag,
    ZoomIn,
    ZoomOut,
    SetZoom,
    SetCenter,
    SetRotation,
    RotateBy,
    Status,
    Demo,
    Screenshot,
    NaviPause,
    NaviResume,
    NaviPauseToggle,
    NaviStop,
    OfflineRefresh,
    OfflineDownload,
    OfflineDelete,
    OfflineListAll,
    OfflineListDownloaded,
    OfflineStatus,
    OfflineListCities,
    OfflineListDownloadedCities,
    RouteTileDownload,
    RouteTileCancel,
    RouteTileDelete,
    RouteTileStatus,
    RouteTileLogs,
    ReverseGeocodeRun,
    ReverseGeocodeStatus,
    ReverseGeocodeBody,
    PoiSearchNearby,
    PoiSearchSelect,
    PoiSearchStatus,
    PoiSearchResults,
    GeocodeSearchSetKeyword,
    GeocodeSearchSetCity,
    GeocodeSearchRun,
    GeocodeSearchSelect,
    GeocodeSearchStatus,
    MecpInit,
    MecpUninit,
    MecpUpdateConfig,
    MecpRequestData,
    MecpQueryData,
    MecpDeleteData,
    MecpRecognize,
    MecpRecognizeByAoiUid,
    MecpPickupAoiList,
    MecpPickupAoiByUid,
    MecpLog,
    MecpStatus,
};

struct MapCommandRequest {
    explicit MapCommandRequest(CommandType command_type) : type(command_type) {}

    CommandType type;
    float x1{0.0f};
    float y1{0.0f};
    float x2{0.0f};
    float y2{0.0f};
    int duration_ms{0};
    double lng{0.0};
    double lat{0.0};
    float zoom{0.0f};
    double degrees{0.0};
    int demo_id{0};
    int index{0};
    int radius{0};
    std::string path;
    std::string text;
    std::string center;
    std::string uid;      // for mecp recognize-by-uid / pickup-aoi-by-uid
    int encrypt{0};       // for mecp update-config
    int place_type{13};   // for mecp request-data / pickup-aoi-list (default WATER=13)
    int coord_type{2};    // for mecp coords (default BD09LL=2)

    std::mutex mutex;
    std::condition_variable cv;
    bool done{false};
    std::string result;
};

std::string PushCommandAndWait(MapCommandRequest& request);

std::vector<std::string> Split(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> parts;
    std::string part;
    while (iss >> part) {
        parts.push_back(part);
    }
    return parts;
}

bool ParseFloat(const std::string& s, float& out) {
    char* end = nullptr;
    errno = 0;
    float value = std::strtof(s.c_str(), &end);
    if (errno != 0 || end == s.c_str() || *end != '\0' || !std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
}

bool ParseDouble(const std::string& s, double& out) {
    char* end = nullptr;
    errno = 0;
    double value = std::strtod(s.c_str(), &end);
    if (errno != 0 || end == s.c_str() || *end != '\0' || !std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
}

bool ParseInt(const std::string& s, int& out) {
    char* end = nullptr;
    errno = 0;
    long value = std::strtol(s.c_str(), &end, 10);
    if (errno != 0 || end == s.c_str() || *end != '\0') {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

std::string BoolJson(bool value) {
    return value ? "true" : "false";
}

std::string JsonEscape(const std::string& value) {
    std::ostringstream oss;
    for (char ch : value) {
        switch (ch) {
        case '\\': oss << "\\\\"; break;
        case '"': oss << "\\\""; break;
        case '\n': oss << "\\n"; break;
        case '\r': oss << "\\r"; break;
        case '\t': oss << "\\t"; break;
        default:
            if (static_cast<unsigned char>(ch) < 0x20) {
                oss << "\\u00";
                const char* hex = "0123456789abcdef";
                oss << hex[(ch >> 4) & 0x0f] << hex[ch & 0x0f];
            } else {
                oss << ch;
            }
            break;
        }
    }
    return oss.str();
}

std::string JsonString(const std::string& value) {
    return "\"" + JsonEscape(value) + "\"";
}

std::string JoinParts(const std::vector<std::string>& parts, size_t begin, size_t end) {
    std::ostringstream oss;
    for (size_t i = begin; i < end && i < parts.size(); ++i) {
        if (i > begin) {
            oss << ' ';
        }
        oss << parts[i];
    }
    return oss.str();
}

std::string FormatDemoList() {
    return "OK demo list [{\"id\":0,\"name\":\"DefaultMap\"},"
           "{\"id\":2,\"name\":\"DrawMarker\"},"
           "{\"id\":3,\"name\":\"OfflineDownload\"},"
           "{\"id\":4,\"name\":\"RouteTileDownload\"},"
           "{\"id\":7,\"name\":\"WalkingGuidebookNavi\"},"
           "{\"id\":8,\"name\":\"RouteSearch\"},"
           "{\"id\":9,\"name\":\"ReverseGeocode\"},"
           "{\"id\":10,\"name\":\"PoiSearch\"},"
           "{\"id\":13,\"name\":\"GeocodeSearch\"}]";
}

std::string FormatHelp(const std::string& topic) {
    if (topic.empty()) {
        return
            "OK help\n"
            "Usage: help [general|map|demo|navi|offline|route-tile|reverse-geocode|poi-search|geocode-search]\n"
            "Topics: general, map, demo, navi, offline, route-tile, reverse-geocode, poi-search, geocode-search";
    }
    if (topic == "general") {
        return
            "OK help general\n"
            "  ping\n"
            "  status\n"
            "  help [topic]\n"
            "  quit | exit\n"
            "  screenshot [path]";
    }
    if (topic == "map") {
        return
            "OK help map\n"
            "  tap x y\n"
            "  drag x1 y1 x2 y2 duration_ms\n"
            "  zoom-in\n"
            "  zoom-out\n"
            "  set-zoom zoom\n"
            "  set-center lng lat\n"
            "  set-rotation angle\n"
            "  rotate-by degrees";
    }
    if (topic == "demo") {
        return
            "OK help demo\n"
            "  demo id\n"
            "  demo list";
    }
    if (topic == "navi") {
        return
            "OK help navi\n"
            "  navi status\n"
            "  navi wait-progress target [timeout_ms]\n"
            "  navi pause\n"
            "  navi resume\n"
            "  navi pause-toggle\n"
            "  navi stop";
    }
    if (topic == "offline") {
        return
            "OK help offline\n"
            "  offline refresh\n"
            "  offline download city_name\n"
            "  offline delete city_name\n"
            "  offline list\n"
            "  offline list downloaded\n"
            "  offline status\n"
            "  offline list-cities\n"
            "  offline list-downloaded";
    }
    if (topic == "route-tile") {
        return
            "OK help route-tile\n"
            "  route-tile download\n"
            "  route-tile cancel\n"
            "  route-tile delete\n"
            "  route-tile status\n"
            "  route-tile logs";
    }
    if (topic == "reverse-geocode") {
        return
            "OK help reverse-geocode\n"
            "  reverse-geocode lat lon\n"
            "  reverse-geocode status\n"
            "  reverse-geocode body";
    }
    if (topic == "poi-search") {
        return
            "OK help poi-search\n"
            "  poi-search nearby keyword center_lat,center_lng radius\n"
            "  poi-search select index\n"
            "  poi-search status\n"
            "  poi-search results";
    }
    if (topic == "geocode-search") {
        return
            "OK help geocode-search\n"
            "  geocode-search set-keyword name\n"
            "  geocode-search set-city city\n"
            "  geocode-search run\n"
            "  geocode-search select index\n"
            "  geocode-search status";
    }
    return "ERR unknown help topic: " + topic;
}

std::string FormatNaviState(const MapRuntime::WalkingRouteNaviState& state) {
    std::ostringstream oss;
    oss << "{\"active\":" << BoolJson(state.active)
        << ",\"paused\":" << BoolJson(state.paused)
        << ",\"completed\":" << BoolJson(state.completed)
        << ",\"current_index\":" << state.current_index
        << ",\"total_points\":" << state.total_points
        << ",\"progress_ratio\":" << state.progress_ratio
        << ",\"lng\":" << state.lng
        << ",\"lat\":" << state.lat
        << ",\"heading\":" << state.heading
        << "}";
    return oss.str();
}

std::string FormatStatus() {
    double lng = 0.0;
    double lat = 0.0;
    const bool has_center = MapGetCenterPoint(lng, lat);
    std::ostringstream oss;
    oss << "OK status {\"demo_id\":" << GetActiveDemoId()
        << ",\"map_ready\":" << BoolJson(IsMapReady())
        << ",\"map_status\":" << JsonString(GetMapStatus())
        << ",\"zoom\":" << GetMapZoomLevel()
        << ",\"rotation\":" << GetMapRotationAngle()
        << ",\"has_center\":" << BoolJson(has_center);
    if (has_center) {
        oss << ",\"lng\":" << lng << ",\"lat\":" << lat;
    }
    oss << "}";
    return oss.str();
}

std::string FormatOfflineSnapshot(const OfflineRuntimeSnapshot& snapshot, bool only_downloaded) {
    std::ostringstream oss;
    oss << "{\"status_text\":" << JsonString(snapshot.status_text) << ",\"cities\":[";
    bool first = true;
    for (const auto& city : snapshot.cities) {
        if (only_downloaded && city.can_download) {
            continue;
        }
        if (!first) {
            oss << ",";
        }
        first = false;
        oss << "{\"city_name\":" << JsonString(city.city_name)
            << ",\"status_text\":" << JsonString(city.status_text)
            << ",\"progress_percent\":" << city.progress_percent
            << ",\"downloaded_bytes\":" << city.downloaded_bytes
            << ",\"total_bytes\":" << city.total_bytes
            << ",\"can_download\":" << BoolJson(city.can_download)
            << ",\"can_delete\":" << BoolJson(city.can_delete)
            << "}";
    }
    oss << "]}";
    return oss.str();
}

std::string FormatRouteTileSnapshot(const RouteTileRuntimeSnapshot& snapshot, bool include_logs) {
    std::ostringstream oss;
    oss << "{\"route_path\":" << JsonString(snapshot.route_path)
        << ",\"status_text\":" << JsonString(snapshot.status_text)
        << ",\"progress_percent\":" << snapshot.progress_percent
        << ",\"is_completed\":" << BoolJson(snapshot.is_completed)
        << ",\"success_count\":" << snapshot.success_count
        << ",\"failure_count\":" << snapshot.failure_count
        << ",\"total_count\":" << snapshot.total_count
        << ",\"completed_count\":" << snapshot.completed_count;
    if (include_logs) {
        oss << ",\"logs\":[";
        for (size_t i = 0; i < snapshot.log_lines.size(); ++i) {
            if (i > 0) {
                oss << ",";
            }
            oss << JsonString(snapshot.log_lines[i]);
        }
        oss << "]";
    }
    oss << "}";
    return oss.str();
}

std::string FormatReverseGeocodeSnapshot(const ReverseGeocodeRuntimeSnapshot& snapshot, bool include_body) {
    std::ostringstream oss;
    oss << "{\"status_text\":" << JsonString(snapshot.status_text)
        << ",\"error_code\":" << snapshot.error_code
        << ",\"requesting\":" << BoolJson(snapshot.requesting);
    if (include_body) {
        oss << ",\"response_body\":" << JsonString(snapshot.response_body)
            << ",\"body_lines\":[";
        for (size_t i = 0; i < snapshot.body_lines.size(); ++i) {
            if (i > 0) {
                oss << ",";
            }
            oss << JsonString(snapshot.body_lines[i]);
        }
        oss << "]";
    }
    oss << "}";
    return oss.str();
}

std::string FormatPoiSearchSnapshot(const PoiSearchRuntimeSnapshot& snapshot, bool include_results) {
    std::ostringstream oss;
    oss << "{\"keyword\":" << JsonString(snapshot.poi_keyword)
        << ",\"center\":" << JsonString(snapshot.poi_center)
        << ",\"radius\":" << JsonString(snapshot.poi_radius)
        << ",\"searching\":" << BoolJson(snapshot.searching)
        << ",\"selected_index\":" << snapshot.selected_index
        << ",\"list_hint\":" << JsonString(snapshot.list_hint)
        << ",\"result_count\":" << snapshot.results.size();
    if (include_results) {
        oss << ",\"results\":[";
        for (size_t i = 0; i < snapshot.results.size(); ++i) {
            if (i > 0) {
                oss << ",";
            }
            const auto& item = snapshot.results[i];
            oss << "{\"index\":" << i
                << ",\"name\":" << JsonString(item.name)
                << ",\"distance_m\":" << item.distance_m
                << ",\"latitude\":" << item.latitude
                << ",\"longitude\":" << item.longitude
                << "}";
        }
        oss << "]";
    }
    oss << "}";
    return oss.str();
}

std::string FormatGeocodeSearchSnapshot(const GeoCodeSearchRuntimeSnapshot& snapshot, bool include_results) {
    std::ostringstream oss;
    oss << "{\"keyword\":" << JsonString(snapshot.keyword)
        << ",\"city\":" << JsonString(snapshot.city)
        << ",\"searching\":" << BoolJson(snapshot.searching)
        << ",\"selected_index\":" << snapshot.selected_index
        << ",\"list_hint\":" << JsonString(snapshot.list_hint)
        << ",\"result_count\":" << snapshot.results.size();
    if (include_results) {
        oss << ",\"results\":[";
        for (size_t i = 0; i < snapshot.results.size(); ++i) {
            if (i > 0) {
                oss << ",";
            }
            const auto& item = snapshot.results[i];
            oss << "{\"index\":" << i
                << ",\"name\":" << JsonString(item.name)
                << ",\"level\":" << JsonString(item.level)
                << ",\"precise\":" << BoolJson(item.precise)
                << ",\"confidence\":" << item.confidence
                << ",\"comprehension\":" << item.comprehension
                << ",\"latitude\":" << item.latitude
                << ",\"longitude\":" << item.longitude
                << "}";
        }
        oss << "]";
    }
    oss << "}";
    return oss.str();
}

std::string FormatMecpSnapshot(const MecpRuntimeSnapshot& snap) {
    std::ostringstream oss;
    oss << "{\"initialized\":" << BoolJson(snap.initialized)
        << ",\"status_text\":" << JsonString(snap.status_text)
        << ",\"dataset_count\":" << snap.local_datasets.size()
        << ",\"datasets\":[";
    bool first = true;
    for (const auto& d : snap.local_datasets) {
        if (!first) oss << ",";
        first = false;
        oss << "{\"hashcode\":" << JsonString(d.hashcode)
            << ",\"city_name\":" << JsonString(d.city_name)
            << ",\"lat\":" << d.lat
            << ",\"lng\":" << d.lng
            << ",\"place_type\":" << d.place_type
            << "}";
    }
    oss << "],\"recognize_count\":" << snap.recognize_results.size();
    if (!snap.recognize_results.empty()) {
        const auto& r0 = snap.recognize_results[0];
        oss << ",\"recognize_error\":" << r0.error_code
            << ",\"recognize_result_count\":" << r0.results.size();
        if (!r0.results.empty()) {
            oss << ",\"first_uid\":" << JsonString(r0.results[0].uid)
                << ",\"first_name\":" << JsonString(r0.results[0].name)
                << ",\"in_aoi\":" << BoolJson(r0.results[0].is_in_aoi_area);
        }
    }
    const auto& pr = snap.last_pickup_result;
    oss << ",\"pickup_error\":" << pr.error_code
        << ",\"pickup_aoi_count\":" << pr.aoi_count;
    if (!pr.uids.empty()) {
        oss << ",\"pickup_first_uid\":" << JsonString(pr.uids[0]);
    }
    oss << "}";
    return oss.str();
}

std::string FormatMecpLog(const MecpRuntimeSnapshot& snap) {
    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (const auto& line : snap.log_lines) {
        if (!first) oss << ",";
        first = false;
        oss << JsonString(line);
    }
    oss << "]";
    return oss.str();
}

std::string HandleNaviCommand(const std::vector<std::string>& parts) {
    if (parts.size() < 2) {
        return "ERR usage: navi status | navi wait-progress target [timeout_ms] | navi pause | navi resume | navi pause-toggle | navi stop";
    }
    if (parts[1] == "status") {
        return "OK navi " + FormatNaviState(GetWalkingRouteNaviState());
    }
    if (parts[1] == "wait-progress") {
        if (parts.size() < 3 || parts.size() > 4) {
            return "ERR usage: navi wait-progress target [timeout_ms]";
        }
        double target = 0.0;
        if (!ParseDouble(parts[2], target) || target < 0.0 || target > 1.0) {
            return "ERR invalid navi progress target";
        }
        int timeout_ms = 30000;
        if (parts.size() == 4 && (!ParseInt(parts[3], timeout_ms) || timeout_ms < 0)) {
            return "ERR invalid navi wait timeout";
        }
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
        MapRuntime::WalkingRouteNaviState state;
        do {
            state = GetWalkingRouteNaviState();
            if (state.total_points > 0 && state.progress_ratio >= target) {
                return "OK navi progress " + FormatNaviState(state);
            }
            if (state.completed && target >= 1.0 && state.progress_ratio >= 1.0) {
                return "OK navi progress " + FormatNaviState(state);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        } while (std::chrono::steady_clock::now() < deadline);
        state = GetWalkingRouteNaviState();
        return "ERR navi progress timeout target=" + parts[2] + " state=" + FormatNaviState(state);
    }
    if (parts[1] == "pause") {
        MapCommandRequest request(CommandType::NaviPause);
        return PushCommandAndWait(request);
    }
    if (parts[1] == "resume") {
        MapCommandRequest request(CommandType::NaviResume);
        return PushCommandAndWait(request);
    }
    if (parts[1] == "pause-toggle") {
        MapCommandRequest request(CommandType::NaviPauseToggle);
        return PushCommandAndWait(request);
    }
    if (parts[1] == "stop") {
        MapCommandRequest request(CommandType::NaviStop);
        return PushCommandAndWait(request);
    }
    return "ERR unknown navi command: " + parts[1];
}

std::string DefaultScreenshotPath() {
    (void)::mkdir("logs", 0755);

    std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_r(&now, &tm);

    char buf[128];
    std::strftime(buf, sizeof(buf), "logs/sdl_canvas_%Y%m%d_%H%M%S.bmp", &tm);
    return std::string(buf);
}

bool EnsureParentDirectoryExists(const std::string& path) {
    const std::size_t slash = path.find_last_of('/');
    if (slash == std::string::npos || slash == 0) {
        return true;
    }

    std::string current;
    std::size_t pos = 0;
    while (pos < slash) {
        std::size_t next = path.find('/', pos);
        if (next == std::string::npos || next > slash) {
            next = slash;
        }
        if (next > pos) {
            if (!current.empty()) {
                current.push_back('/');
            }
            current.append(path, pos, next - pos);
            if (::mkdir(current.c_str(), 0755) != 0 && errno != EEXIST) {
                return false;
            }
        }
        pos = next + 1;
    }
    return true;
}

bool HasExtensionCaseInsensitive(const std::string& path, const std::string& extension) {
    if (path.size() < extension.size()) {
        return false;
    }
    return std::equal(extension.rbegin(), extension.rend(), path.rbegin(),
                      [](char a, char b) {
                          return std::tolower(static_cast<unsigned char>(a)) ==
                                 std::tolower(static_cast<unsigned char>(b));
                      });
}

void WriteAll(int fd, const std::string& data) {
    const char* ptr = data.c_str();
    size_t remaining = data.size();
    while (remaining > 0) {
        ssize_t written = ::write(fd, ptr, remaining);
        if (written <= 0) {
            if (errno == EINTR) {
                continue;
            }
            return;
        }
        ptr += written;
        remaining -= static_cast<size_t>(written);
    }
}

CapturedScreenshot CaptureRendererScreenshot(SDL_Renderer* renderer,
                                             MapCommandRequest* request,
                                             const std::string& requested_path) {
    CapturedScreenshot capture;
    capture.request = request;
    if (renderer == nullptr) {
        capture.error = "ERR screenshot renderer unavailable";
        return capture;
    }

    int renderer_width = 0;
    int renderer_height = 0;
    if (SDL_GetRendererOutputSize(renderer, &renderer_width, &renderer_height) != 0 ||
        renderer_width <= 0 || renderer_height <= 0) {
        capture.error = std::string("ERR screenshot size failed: ") + SDL_GetError();
        return capture;
    }

    // 原逻辑：截取整个 SDL window。
    // int width = renderer_width;
    // int height = renderer_height;
    // SDL_Rect read_rect{0, 0, width, height};

    // 当前需求：只截取左上角地图视角区域。
    SDL_Rect read_rect{0, 0,
                       std::min(simulator::GetMapWidth(), renderer_width),
                       std::min(simulator::GetMapHeight(), renderer_height)};
    const int width = read_rect.w;
    const int height = read_rect.h;

    capture.path = requested_path.empty() ? DefaultScreenshotPath() : requested_path;
    if (!EnsureParentDirectoryExists(capture.path)) {
        capture.error = "ERR screenshot mkdir failed: " + capture.path;
        return capture;
    }

    capture.surface = SDL_CreateRGBSurfaceWithFormat(
        0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
    if (capture.surface == nullptr) {
        capture.error = std::string("ERR screenshot surface failed: ") + SDL_GetError();
        return capture;
    }

    const int read_ok = SDL_RenderReadPixels(renderer, &read_rect, SDL_PIXELFORMAT_ARGB8888,
                                             capture.surface->pixels, capture.surface->pitch);
    if (read_ok != 0) {
        capture.error = std::string("ERR screenshot read failed: ") + SDL_GetError();
        SDL_FreeSurface(capture.surface);
        capture.surface = nullptr;
    }
    return capture;
}

std::string SaveCapturedScreenshot(CapturedScreenshot& capture) {
    if (!capture.error.empty()) {
        return capture.error;
    }
    const bool save_png = HasExtensionCaseInsensitive(capture.path, ".png");
    const int save_ok = save_png ? IMG_SavePNG(capture.surface, capture.path.c_str())
                                 : SDL_SaveBMP(capture.surface, capture.path.c_str());
    SDL_FreeSurface(capture.surface);
    capture.surface = nullptr;
    if (save_ok != 0) {
        return std::string("ERR screenshot save failed: ") + SDL_GetError();
    }
    return "OK screenshot " + capture.path;
}

void CompleteRequest(MapCommandRequest& request, const std::string& result) {
    {
        std::lock_guard<std::mutex> lk(request.mutex);
        request.result = result;
        request.done = true;
    }
    request.cv.notify_one();
}

std::string PushCommandAndWait(MapCommandRequest& request) {
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_USEREVENT;
    event.user.code = kMapCommandEventCode;
    event.user.data1 = &request;
    if (SDL_PushEvent(&event) != 1) {
        return "ERR command event failed";
    }

    std::unique_lock<std::mutex> lk(request.mutex);
    if (!request.cv.wait_for(lk, std::chrono::seconds(5), [&]() { return request.done; })) {
        return "ERR command timed out";
    }
    return request.result;
}

std::string HandleCommand(const std::string& line) {
    auto parts = Split(line);
    if (parts.empty()) {
        return "ERR empty command";
    }
    const std::string& cmd = parts[0];

    if (cmd == "ping") {
        return "OK pong";
    }

    if (cmd == "help") {
        if (parts.size() > 2) {
            return "ERR usage: help [topic]";
        }
        return FormatHelp(parts.size() == 2 ? parts[1] : "");
    }

    if (cmd == "status") {
        MapCommandRequest request(CommandType::Status);
        return PushCommandAndWait(request);
    }

    if (cmd == "navi") {
        return HandleNaviCommand(parts);
    }

    if (cmd == "quit" || cmd == "exit") {
        MapCommandRequest request(CommandType::Quit);
        return PushCommandAndWait(request);
    }

    if (cmd == "tap") {
        if (parts.size() != 3) return "ERR usage: tap x y";
        float x = 0.0f;
        float y = 0.0f;
        if (!ParseFloat(parts[1], x) || !ParseFloat(parts[2], y)) return "ERR invalid coordinate";
        MapCommandRequest request(CommandType::Tap);
        request.x1 = x;
        request.y1 = y;
        return PushCommandAndWait(request);
    }

    if (cmd == "drag") {
        if (parts.size() != 6) return "ERR usage: drag x1 y1 x2 y2 duration_ms";
        float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
        int duration_ms = 0;
        if (!ParseFloat(parts[1], x1) || !ParseFloat(parts[2], y1) ||
            !ParseFloat(parts[3], x2) || !ParseFloat(parts[4], y2) ||
            !ParseInt(parts[5], duration_ms)) {
            return "ERR invalid drag argument";
        }
        MapCommandRequest request(CommandType::Drag);
        request.x1 = x1;
        request.y1 = y1;
        request.x2 = x2;
        request.y2 = y2;
        request.duration_ms = duration_ms;
        return PushCommandAndWait(request);
    }

    if (cmd == "zoom-in") {
        MapCommandRequest request(CommandType::ZoomIn);
        return PushCommandAndWait(request);
    }

    if (cmd == "zoom-out") {
        MapCommandRequest request(CommandType::ZoomOut);
        return PushCommandAndWait(request);
    }

    if (cmd == "set-zoom") {
        if (parts.size() != 2) return "ERR usage: set-zoom zoom";
        float zoom = 0.0f;
        if (!ParseFloat(parts[1], zoom)) return "ERR invalid zoom";
        MapCommandRequest request(CommandType::SetZoom);
        request.zoom = zoom;
        return PushCommandAndWait(request);
    }

    if (cmd == "set-center") {
        if (parts.size() != 3) return "ERR usage: set-center lng lat";
        double lng = 0.0;
        double lat = 0.0;
        if (!ParseDouble(parts[1], lng) || !ParseDouble(parts[2], lat)) return "ERR invalid center";
        MapCommandRequest request(CommandType::SetCenter);
        request.lng = lng;
        request.lat = lat;
        return PushCommandAndWait(request);
    }

    if (cmd == "set-rotation") {
        if (parts.size() != 2) return "ERR usage: set-rotation angle";
        double degrees = 0.0;
        if (!ParseDouble(parts[1], degrees)) return "ERR invalid rotation";
        MapCommandRequest request(CommandType::SetRotation);
        request.degrees = degrees;
        return PushCommandAndWait(request);
    }

    if (cmd == "rotate-by") {
        if (parts.size() != 2) return "ERR usage: rotate-by degrees";
        double degrees = 0.0;
        if (!ParseDouble(parts[1], degrees)) return "ERR invalid rotation";
        MapCommandRequest request(CommandType::RotateBy);
        request.degrees = degrees;
        return PushCommandAndWait(request);
    }

    if (cmd == "demo") {
        if (parts.size() == 2 && parts[1] == "list") {
            return FormatDemoList();
        }
        if (parts.size() != 2) return "ERR usage: demo id | demo list";
        int demo_id = 0;
        if (!ParseInt(parts[1], demo_id)) return "ERR invalid demo id";
        MapCommandRequest request(CommandType::Demo);
        request.demo_id = demo_id;
        return PushCommandAndWait(request);
    }

    if (cmd == "offline") {
        if (parts.size() < 2) {
            return "ERR usage: offline refresh | offline download city_name | offline delete city_name | offline list | offline list downloaded | offline status | offline list-cities | offline list-downloaded";
        }
        if (parts[1] == "refresh" && parts.size() == 2) {
            MapCommandRequest request(CommandType::OfflineRefresh);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "download" && parts.size() >= 3) {
            MapCommandRequest request(CommandType::OfflineDownload);
            request.text = JoinParts(parts, 2, parts.size());
            return PushCommandAndWait(request);
        }
        if (parts[1] == "delete" && parts.size() >= 3) {
            MapCommandRequest request(CommandType::OfflineDelete);
            request.text = JoinParts(parts, 2, parts.size());
            return PushCommandAndWait(request);
        }
        if (parts[1] == "list" && parts.size() == 2) {
            MapCommandRequest request(CommandType::OfflineListAll);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "list" && parts.size() == 3 && parts[2] == "downloaded") {
            MapCommandRequest request(CommandType::OfflineListDownloaded);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "status" && parts.size() == 2) {
            MapCommandRequest request(CommandType::OfflineStatus);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "list-cities" && parts.size() == 2) {
            MapCommandRequest request(CommandType::OfflineListCities);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "list-downloaded" && parts.size() == 2) {
            MapCommandRequest request(CommandType::OfflineListDownloadedCities);
            return PushCommandAndWait(request);
        }
        return "ERR unknown offline command";
    }

    if (cmd == "route-tile") {
        if (parts.size() != 2) {
            return "ERR usage: route-tile download | route-tile cancel | route-tile delete | route-tile status | route-tile logs";
        }
        if (parts[1] == "download") {
            MapCommandRequest request(CommandType::RouteTileDownload);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "cancel") {
            MapCommandRequest request(CommandType::RouteTileCancel);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "delete") {
            MapCommandRequest request(CommandType::RouteTileDelete);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "status") {
            MapCommandRequest request(CommandType::RouteTileStatus);
            return PushCommandAndWait(request);
        }
        if (parts[1] == "logs") {
            MapCommandRequest request(CommandType::RouteTileLogs);
            return PushCommandAndWait(request);
        }
        return "ERR unknown route-tile command";
    }

    if (cmd == "reverse-geocode") {
        if (parts.size() == 3) {
            double lat = 0.0;
            double lon = 0.0;
            if (!ParseDouble(parts[1], lat) || !ParseDouble(parts[2], lon)) return "ERR invalid reverse-geocode coordinate";
            MapCommandRequest request(CommandType::ReverseGeocodeRun);
            request.lat = lat;
            request.lng = lon;
            return PushCommandAndWait(request);
        }
        if (parts.size() == 2 && parts[1] == "status") {
            MapCommandRequest request(CommandType::ReverseGeocodeStatus);
            return PushCommandAndWait(request);
        }
        if (parts.size() == 2 && parts[1] == "body") {
            MapCommandRequest request(CommandType::ReverseGeocodeBody);
            return PushCommandAndWait(request);
        }
        return "ERR usage: reverse-geocode lat lon | reverse-geocode status | reverse-geocode body";
    }

    if (cmd == "poi-search") {
        if (parts.size() >= 5 && parts[1] == "nearby") {
            int radius = 0;
            if (!ParseInt(parts[parts.size() - 1], radius)) return "ERR invalid poi-search radius";
            MapCommandRequest request(CommandType::PoiSearchNearby);
            request.text = JoinParts(parts, 2, parts.size() - 2);
            request.center = parts[parts.size() - 2];
            request.radius = radius;
            return PushCommandAndWait(request);
        }
        if (parts.size() == 3 && parts[1] == "select") {
            int index = 0;
            if (!ParseInt(parts[2], index)) return "ERR invalid poi-search index";
            MapCommandRequest request(CommandType::PoiSearchSelect);
            request.index = index;
            return PushCommandAndWait(request);
        }
        if (parts.size() == 2 && parts[1] == "status") {
            MapCommandRequest request(CommandType::PoiSearchStatus);
            return PushCommandAndWait(request);
        }
        if (parts.size() == 2 && parts[1] == "results") {
            MapCommandRequest request(CommandType::PoiSearchResults);
            return PushCommandAndWait(request);
        }
        return "ERR usage: poi-search nearby keyword center_lat,center_lng radius | poi-search select index | poi-search status | poi-search results";
    }

    if (cmd == "geocode-search") {
        if (parts.size() == 3 && parts[1] == "set-keyword") {
            MapCommandRequest request(CommandType::GeocodeSearchSetKeyword);
            request.text = parts[2];
            return PushCommandAndWait(request);
        }
        if (parts.size() >= 3 && parts[1] == "set-city") {
            MapCommandRequest request(CommandType::GeocodeSearchSetCity);
            request.text = JoinParts(parts, 2, parts.size());
            return PushCommandAndWait(request);
        }
        if (parts.size() == 2 && parts[1] == "run") {
            MapCommandRequest request(CommandType::GeocodeSearchRun);
            return PushCommandAndWait(request);
        }
        if (parts.size() == 3 && parts[1] == "select") {
            int index = 0;
            if (!ParseInt(parts[2], index)) return "ERR invalid geocode-search index";
            MapCommandRequest request(CommandType::GeocodeSearchSelect);
            request.index = index;
            return PushCommandAndWait(request);
        }
        if (parts.size() == 2 && parts[1] == "status") {
            MapCommandRequest request(CommandType::GeocodeSearchStatus);
            return PushCommandAndWait(request);
        }
        return "ERR usage: geocode-search set-keyword name | geocode-search set-city city | geocode-search run | geocode-search select index | geocode-search status";
    }

    if (cmd == "mecp") {
        if (parts.size() < 2) {
            return "ERR usage: mecp <subcommand> [args]";
        }
        const std::string& sub = parts[1];

        if (sub == "init" && parts.size() == 2) {
            MapCommandRequest request(CommandType::MecpInit);
            return PushCommandAndWait(request);
        }
        if (sub == "uninit" && parts.size() == 2) {
            MapCommandRequest request(CommandType::MecpUninit);
            return PushCommandAndWait(request);
        }
        if (sub == "update-config" && parts.size() == 3) {
            int enc = 0;
            if (!ParseInt(parts[2], enc)) return "ERR invalid encrypt value";
            MapCommandRequest request(CommandType::MecpUpdateConfig);
            request.encrypt = enc;
            return PushCommandAndWait(request);
        }
        if (sub == "request-data" && parts.size() == 4) {
            double lat = 0.0, lng = 0.0;
            if (!ParseDouble(parts[2], lat)) return "ERR invalid lat";
            if (!ParseDouble(parts[3], lng)) return "ERR invalid lng";
            MapCommandRequest request(CommandType::MecpRequestData);
            request.lat = lat;
            request.lng = lng;
            request.coord_type = 2;
            request.place_type = 13;
            return PushCommandAndWait(request);
        }
        if (sub == "query" && parts.size() == 2) {
            MapCommandRequest request(CommandType::MecpQueryData);
            return PushCommandAndWait(request);
        }
        if (sub == "delete" && parts.size() == 3) {
            MapCommandRequest request(CommandType::MecpDeleteData);
            request.text = parts[2];
            return PushCommandAndWait(request);
        }
        if (sub == "recognize" && parts.size() == 4) {
            double lat = 0.0, lng = 0.0;
            if (!ParseDouble(parts[2], lat)) return "ERR invalid lat";
            if (!ParseDouble(parts[3], lng)) return "ERR invalid lng";
            MapCommandRequest request(CommandType::MecpRecognize);
            request.lat = lat;
            request.lng = lng;
            request.coord_type = 2;
            request.place_type = 13;
            return PushCommandAndWait(request);
        }
        if (sub == "recognize-by-uid" && parts.size() == 5) {
            double lat = 0.0, lng = 0.0;
            if (!ParseDouble(parts[2], lat)) return "ERR invalid lat";
            if (!ParseDouble(parts[3], lng)) return "ERR invalid lng";
            MapCommandRequest request(CommandType::MecpRecognizeByAoiUid);
            request.lat = lat;
            request.lng = lng;
            request.coord_type = 2;
            request.uid = parts[4];
            return PushCommandAndWait(request);
        }
        if (sub == "pickup-aoi-list" && parts.size() == 5) {
            double lat = 0.0, lng = 0.0;
            int rad = 0;
            if (!ParseDouble(parts[2], lat)) return "ERR invalid lat";
            if (!ParseDouble(parts[3], lng)) return "ERR invalid lng";
            if (!ParseInt(parts[4], rad)) return "ERR invalid radius";
            MapCommandRequest request(CommandType::MecpPickupAoiList);
            request.lat = lat;
            request.lng = lng;
            request.radius = rad;
            request.coord_type = 2;
            request.place_type = 13;
            return PushCommandAndWait(request);
        }
        if (sub == "pickup-aoi-by-uid" && parts.size() == 3) {
            MapCommandRequest request(CommandType::MecpPickupAoiByUid);
            request.uid = parts[2];
            return PushCommandAndWait(request);
        }
        if (sub == "log" && parts.size() == 2) {
            MapCommandRequest request(CommandType::MecpLog);
            return PushCommandAndWait(request);
        }
        if (sub == "status" && parts.size() == 2) {
            MapCommandRequest request(CommandType::MecpStatus);
            return PushCommandAndWait(request);
        }
        return "ERR usage: mecp init|uninit|update-config|request-data|query|delete|recognize|recognize-by-uid|pickup-aoi-list|pickup-aoi-by-uid|log|status";
    }

    if (cmd == "screenshot" || cmd == "snapshot") {
        if (parts.size() > 2) return "ERR usage: screenshot [path]";
        MapCommandRequest request(CommandType::Screenshot);
        if (parts.size() == 2) {
            request.path = parts[1];
        }
        return PushCommandAndWait(request);
    }

    return "ERR unknown command: " + cmd;
}

void ServerLoop(std::string socket_path) {
    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        std::perror("[command] socket");
        return;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (socket_path.size() >= sizeof(addr.sun_path)) {
        std::fprintf(stderr, "[command] socket path too long: %s\n", socket_path.c_str());
        ::close(fd);
        return;
    }
    std::strncpy(addr.sun_path, socket_path.c_str(), sizeof(addr.sun_path) - 1);
    ::unlink(socket_path.c_str());

    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::perror("[command] bind");
        ::close(fd);
        return;
    }
    if (::listen(fd, 8) != 0) {
        std::perror("[command] listen");
        ::close(fd);
        return;
    }

    {
        std::lock_guard<std::mutex> lk(g_server_mtx);
        g_server_fd = fd;
    }
    std::fprintf(stderr, "[command] listening on %s\n", socket_path.c_str());

    while (g_running.load()) {
        int client = ::accept(fd, nullptr, nullptr);
        if (client < 0) {
            if (g_running.load()) {
                std::perror("[command] accept");
            }
            continue;
        }
        char buf[1024];
        ssize_t n = ::read(client, buf, sizeof(buf) - 1);
        if (n <= 0) {
            ::close(client);
            continue;
        }
        std::string response;
        buf[n] = '\0';
        response = HandleCommand(std::string(buf));
        response.push_back('\n');
        WriteAll(client, response);
        ::close(client);
    }

    ::close(fd);
    ::unlink(socket_path.c_str());
    {
        std::lock_guard<std::mutex> lk(g_server_mtx);
        g_server_fd = -1;
    }
}

void WakeServerAccept() {
    std::string socket_path;
    {
        std::lock_guard<std::mutex> lk(g_server_mtx);
        socket_path = g_socket_path;
    }
    if (socket_path.empty()) {
        return;
    }

    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        return;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (socket_path.size() < sizeof(addr.sun_path)) {
        std::strncpy(addr.sun_path, socket_path.c_str(), sizeof(addr.sun_path) - 1);
        (void)::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    }
    ::close(fd);
}
} // namespace

bool HandleMapCommandEvent(const SDL_Event& event, bool& should_quit, SDL_Renderer* renderer) {
    if (event.type != SDL_USEREVENT || event.user.code != kMapCommandEventCode) {
        return false;
    }

    auto* request = static_cast<MapCommandRequest*>(event.user.data1);
    if (request == nullptr) {
        return true;
    }

    std::string result = "ERR unhandled command";
    switch (request->type) {
    case CommandType::Quit:
        should_quit = true;
        result = "OK quit";
        break;
    case CommandType::Tap:
        (void)OnMapTouchDown(request->x1, request->y1);
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        (void)OnMapTouchUp(request->x1, request->y1);
        (void)PostMapRenderEvent();
        result = "OK tap";
        break;
    case CommandType::Drag: {
        (void)OnMapTouchDown(request->x1, request->y1);
        constexpr int kSteps = 12;
        const int delay_ms = std::max(0, request->duration_ms) / kSteps;
        for (int i = 1; i <= kSteps; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(kSteps);
            float x = request->x1 + (request->x2 - request->x1) * t;
            float y = request->y1 + (request->y2 - request->y1) * t;
            (void)OnMapTouchMove(x, y);
            if (delay_ms > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            }
        }
        (void)OnMapTouchUp(request->x2, request->y2);
        (void)PostMapRenderEvent();
        result = "OK drag";
        break;
    }
    case CommandType::ZoomIn:
        MapZoomIn();
        result = "OK zoom-in";
        break;
    case CommandType::ZoomOut:
        MapZoomOut();
        result = "OK zoom-out";
        break;
    case CommandType::SetZoom:
        MapSetZoomLevel(request->zoom);
        result = "OK set-zoom";
        break;
    case CommandType::SetCenter:
        MapSetCenterPoint(request->lng, request->lat);
        result = "OK set-center";
        break;
    case CommandType::SetRotation:
        MapSetRotationAngle(request->degrees);
        result = "OK set-rotation";
        break;
    case CommandType::RotateBy:
        MapRotateBy(request->degrees);
        result = "OK rotate-by";
        break;
    case CommandType::Status:
        result = FormatStatus();
        break;
    case CommandType::Demo: {
        bool ok = RunMapDemoById(request->demo_id);
        if (ok) {
            SetActiveDemoId(request->demo_id);
        }
        result = ok ? "OK demo" : "ERR demo failed";
        break;
    }
    case CommandType::NaviPause:
        if (!IsWalkingRouteNaviPaused()) {
            ToggleWalkingRouteNaviPause();
        }
        result = "OK navi pause " + FormatNaviState(GetWalkingRouteNaviState());
        break;
    case CommandType::NaviResume:
        if (IsWalkingRouteNaviPaused()) {
            ToggleWalkingRouteNaviPause();
        }
        result = "OK navi resume " + FormatNaviState(GetWalkingRouteNaviState());
        break;
    case CommandType::NaviPauseToggle:
        ToggleWalkingRouteNaviPause();
        result = "OK navi pause-toggle " + FormatNaviState(GetWalkingRouteNaviState());
        break;
    case CommandType::NaviStop:
        StopWalkingRouteNavi();
        result = "OK navi stop " + FormatNaviState(GetWalkingRouteNaviState());
        break;
    case CommandType::OfflineRefresh:
        RefreshOfflineDownloadData();
        result = "OK offline refresh " + FormatOfflineSnapshot(GetOfflineDownloadSnapshot(), false);
        break;
    case CommandType::OfflineDownload: {
        const bool ok = StartOfflineDownloadByCityName(request->text.c_str());
        result = std::string(ok ? "OK" : "ERR") + " offline download " + FormatOfflineSnapshot(GetOfflineDownloadSnapshot(), false);
        break;
    }
    case CommandType::OfflineDelete: {
        const bool ok = DeleteOfflineCityPackageByCityName(request->text.c_str());
        result = std::string(ok ? "OK" : "ERR") + " offline delete " + FormatOfflineSnapshot(GetOfflineDownloadSnapshot(), false);
        break;
    }
    case CommandType::OfflineListAll:
        result = "OK offline list " + FormatOfflineSnapshot(GetOfflineDownloadSnapshot(), false);
        break;
    case CommandType::OfflineListDownloaded:
        result = "OK offline list downloaded " + FormatOfflineSnapshot(GetOfflineDownloadSnapshot(), true);
        break;
    case CommandType::OfflineStatus:
        result = "OK offline status " + JsonString(GetOfflineDownloadSnapshot().status_text);
        break;
    case CommandType::OfflineListCities:
        result = "OK offline list-cities " + FormatOfflineSnapshot(GetOfflineDownloadSnapshot(), false);
        break;
    case CommandType::OfflineListDownloadedCities:
        result = "OK offline list-downloaded " + FormatOfflineSnapshot(GetOfflineDownloadSnapshot(), true);
        break;
    case CommandType::RouteTileDownload: {
        EnterRouteTileDownloadDemo();
        const bool ok = StartRouteTileDownload();
        result = std::string(ok ? "OK" : "ERR") + " route-tile download " + FormatRouteTileSnapshot(GetRouteTileDownloadSnapshot(), false);
        break;
    }
    case CommandType::RouteTileCancel: {
        const bool ok = CancelRouteTileDownload();
        result = std::string(ok ? "OK" : "ERR") + " route-tile cancel " + FormatRouteTileSnapshot(GetRouteTileDownloadSnapshot(), false);
        break;
    }
    case CommandType::RouteTileDelete: {
        EnterRouteTileDownloadDemo();
        const bool ok = DeleteRouteTileData();
        result = std::string(ok ? "OK" : "ERR") + " route-tile delete " + FormatRouteTileSnapshot(GetRouteTileDownloadSnapshot(), false);
        break;
    }
    case CommandType::RouteTileStatus:
        result = "OK route-tile status " + FormatRouteTileSnapshot(GetRouteTileDownloadSnapshot(), false);
        break;
    case CommandType::RouteTileLogs:
        result = "OK route-tile logs " + FormatRouteTileSnapshot(GetRouteTileDownloadSnapshot(), true);
        break;
    case CommandType::ReverseGeocodeRun:
        RequestReverseGeocodeSearch(request->lat, request->lng);
        result = "OK reverse-geocode " + FormatReverseGeocodeSnapshot(GetReverseGeocodeSnapshot(), false);
        break;
    case CommandType::ReverseGeocodeStatus:
        result = "OK reverse-geocode status " + FormatReverseGeocodeSnapshot(GetReverseGeocodeSnapshot(), false);
        break;
    case CommandType::ReverseGeocodeBody:
        result = "OK reverse-geocode body " + FormatReverseGeocodeSnapshot(GetReverseGeocodeSnapshot(), true);
        break;
    case CommandType::PoiSearchNearby:
        SetPoiSearchKeyword(request->text.c_str());
        SetPoiSearchCenter(request->center.c_str());
        SetPoiSearchRadius(std::to_string(request->radius).c_str());
        RunPoiSearchNearby();
        result = "OK poi-search nearby " + FormatPoiSearchSnapshot(GetPoiSearchSnapshot(), false);
        break;
    case CommandType::PoiSearchSelect:
        SelectPoiSearchResult(request->index);
        result = "OK poi-search select " + FormatPoiSearchSnapshot(GetPoiSearchSnapshot(), true);
        break;
    case CommandType::PoiSearchStatus:
        result = "OK poi-search status " + FormatPoiSearchSnapshot(GetPoiSearchSnapshot(), false);
        break;
    case CommandType::PoiSearchResults:
        result = "OK poi-search results " + FormatPoiSearchSnapshot(GetPoiSearchSnapshot(), true);
        break;
    case CommandType::GeocodeSearchSetKeyword:
        SetGeocodeSearchKeyword(request->text.c_str());
        result = "OK geocode-search set-keyword " + FormatGeocodeSearchSnapshot(GetGeocodeSearchSnapshot(), false);
        break;
    case CommandType::GeocodeSearchSetCity:
        SetGeocodeSearchCity(request->text.c_str());
        result = "OK geocode-search set-city " + FormatGeocodeSearchSnapshot(GetGeocodeSearchSnapshot(), false);
        break;
    case CommandType::GeocodeSearchRun:
        RunGeocodeSearch();
        result = "OK geocode-search run " + FormatGeocodeSearchSnapshot(GetGeocodeSearchSnapshot(), true);
        break;
    case CommandType::GeocodeSearchSelect:
        SelectGeocodeSearchResult(request->index);
        result = "OK geocode-search select " + FormatGeocodeSearchSnapshot(GetGeocodeSearchSnapshot(), true);
        break;
    case CommandType::GeocodeSearchStatus:
        result = "OK geocode-search status " + FormatGeocodeSearchSnapshot(GetGeocodeSearchSnapshot(), true);
        break;
    case CommandType::MecpInit:
        MecpInit();
        result = "OK mecp init " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpUninit:
        MecpUninit();
        result = "OK mecp uninit";
        break;
    case CommandType::MecpUpdateConfig:
        MecpUpdateConfig(request->encrypt != 0, std::string{});
        result = "OK mecp update-config " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpRequestData:
        MecpRequestData(request->lat, request->lng,
                        request->coord_type, request->place_type);
        result = "OK mecp request-data " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpQueryData:
        MecpQueryData();
        ProcessMapRenderEvent();
        result = "OK mecp query " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpDeleteData: {
        {
            const auto snap = GetMecpSnapshot();
            int idx = -1;
            for (int i = 0; i < static_cast<int>(snap.local_datasets.size()); ++i) {
                if (snap.local_datasets[static_cast<size_t>(i)].hashcode == request->text) {
                    idx = i;
                    break;
                }
            }
            if (idx >= 0) {
                MecpSelectDataset(idx);
            }
        }
        MecpDeleteSelected();
        ProcessMapRenderEvent();
        result = "OK mecp delete " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    }
    case CommandType::MecpRecognize:
        MecpRecognize(request->lat, request->lng,
                      request->coord_type, request->place_type, 0, 0);
        result = "OK mecp recognize " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpRecognizeByAoiUid:
        MecpRecognizeByAoiUid(request->lat, request->lng,
                               request->coord_type, request->uid);
        result = "OK mecp recognize-by-uid " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpPickupAoiList:
        MecpPickupAoiList(request->lat, request->lng,
                           request->coord_type, request->radius, request->place_type);
        result = "OK mecp pickup-aoi-list " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpPickupAoiByUid:
        MecpPickupAoiByUid(request->uid);
        result = "OK mecp pickup-aoi-by-uid " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::MecpLog:
        result = "OK mecp log " + FormatMecpLog(GetMecpSnapshot());
        break;
    case CommandType::MecpStatus:
        result = "OK mecp status " + FormatMecpSnapshot(GetMecpSnapshot());
        break;
    case CommandType::Screenshot:
        {
            std::lock_guard<std::mutex> lk(g_screenshot_mtx);
            if (g_pending_screenshot_request != nullptr) {
                result = "ERR screenshot already pending";
                break;
            }
            g_pending_screenshot_request = request;
        }
        (void)PostMapRenderEvent();
        return true;
    }

    CompleteRequest(*request, result);
    return true;
}

void CapturePendingMapScreenshotCommand(SDL_Renderer* renderer) {
    MapCommandRequest* request = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_screenshot_mtx);
        request = g_pending_screenshot_request;
        g_pending_screenshot_request = nullptr;
    }
    if (request == nullptr) {
        return;
    }
    g_captured_screenshot = CaptureRendererScreenshot(renderer, request, request->path);
}

void CompleteCapturedMapScreenshotCommand() {
    if (g_captured_screenshot.request == nullptr) {
        return;
    }
    MapCommandRequest* request = g_captured_screenshot.request;
    const std::string result = SaveCapturedScreenshot(g_captured_screenshot);
    g_captured_screenshot = CapturedScreenshot{};
    CompleteRequest(*request, result);
}

bool StartMapCommandServer(const MapCommandServerConfig& config) {
    if (g_running.exchange(true)) {
        return true;
    }
    g_socket_path = config.socket_path.empty() ? "/tmp/mapapp_demo_control.sock" : config.socket_path;
    g_server_thread = std::thread(ServerLoop, g_socket_path);
    return true;
}

void StopMapCommandServer() {
    if (!g_running.exchange(false)) {
        return;
    }
    {
        std::lock_guard<std::mutex> lk(g_server_mtx);
        if (g_server_fd >= 0) {
            ::shutdown(g_server_fd, SHUT_RDWR);
        }
    }
    WakeServerAccept();
    if (g_server_thread.joinable()) {
        g_server_thread.join();
    }
}
