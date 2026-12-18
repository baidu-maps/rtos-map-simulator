#include "utils.h"

#include "app_config.h"
#include "base/base_api.h"
#include "navi/location/location.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits.h>
#include <sstream>
#include <string>
#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <stdlib.h>
#else
#include <unistd.h>
#endif

namespace json = baidu::rtos_map::utils;

namespace {

std::string GetRuntimeBdMapCacheDir();

constexpr double kMetersPerDegreeLat = 111320.0; // 纬度方向上1 度约等于111.32km，用于经纬度和米制坐标之间的近似换算。
constexpr double kMinLongitudeScaleCos = 0.1;    // 经度方向的米制长度随纬度按 cos(lat) 缩小；下限避免极区附近除数过小。
constexpr double kMinSegmentLengthMeters = 1e-6; // 线段短到该阈值以下时法线方向不稳定，直接保留原点。
constexpr double kCoordinateScale = 1000000.0;   // navsimple .data 中经纬度整数坐标的缩放倍率。
constexpr double kYawingOffsetMeters = 80.0;     // 偏航距离明显大于贴路抖动，用于稳定触发偏航判断。
constexpr size_t kYawingOffsetStride = 4;        // 间隔偏移而不是连续偏移，保留部分原始点用于观察偏航前后的轨迹切换。
constexpr const char* kNaviCacheDir = "build/app/bd_map/" MAPSDK_PACKAGE_NAME "/cache/";
// 插值比例避开端点，避免采样点重复落在 step 边界。
constexpr double kOnRouteSampleRatios[] = {0.12, 0.27, 0.43, 0.58, 0.74, 0.89};
// 横向偏移量远小于偏航阈值，只模拟 GPS 抖动，不触发偏航。
constexpr double kOnRouteOffsetsMeters[] = {-1.2, 0.8, 2.1, -2.6, 1.5, -0.7};

struct NaviRouteData {
    std::vector<std::vector<NaviPoint>> segments;
    NaviPoint route_end;
};

/**
 * 按比例在路线线段上插值。
 *
 * @param from 线段起点。
 * @param to 线段终点。
 * @param ratio 插值比例，0 表示起点，1 表示终点。
 */
NaviPoint InterpolateOnSegment(const NaviPoint& from, const NaviPoint& to, double ratio) {
    return {
        from.lng + (to.lng - from.lng) * ratio,
        from.lat + (to.lat - from.lat) * ratio,
        from.dir
    };
}

/**
 * 沿线段法线方向生成横向偏移点。
 *
 * 经纬度先近似换算成米制坐标，再按线段法线偏移，最后换回经纬度。
 *
 * @param point 待偏移的采样点。
 * @param from 当前线段起点。
 * @param to 当前线段终点。
 * @param offset_meters 横向偏移距离，单位为米；正负号表示法线两侧。
 */
NaviPoint OffsetPointAcrossSegment(const NaviPoint& point,
                                   const NaviPoint& from,
                                   const NaviPoint& to,
                                   double offset_meters) {
    // 以采样点所在纬度估算经度方向的米制长度，再把线段向量转换到米制平面。
    const double lat_rad = point.lat * M_PI / 180.0;
    const double meters_per_degree_lng = kMetersPerDegreeLat * std::max(kMinLongitudeScaleCos, std::cos(lat_rad));
    const double dx_meters = (to.lng - from.lng) * meters_per_degree_lng;
    const double dy_meters = (to.lat - from.lat) * kMetersPerDegreeLat;
    const double len = std::sqrt(dx_meters * dx_meters + dy_meters * dy_meters);
    if (len < kMinSegmentLengthMeters) {
        return point;
    }

    // (-dy, dx) 是线段方向 (dx, dy) 的左法线，归一化后按 offset_meters 横向偏移。
    return {
        point.lng + (-dy_meters / len) * offset_meters / meters_per_degree_lng,
        point.lat + (dx_meters / len) * offset_meters / kMetersPerDegreeLat,
        point.dir
    };
}

/**
 * 为贴路模拟生成每个线段上的采样点。
 * 采样点避开端点并施加小幅横向偏移，用于模拟 GPS 轻微漂移但仍可被绑路引擎吸附回路线。
 */
void AppendOnRouteSamples(std::vector<NaviPoint>& points, const std::vector<NaviPoint>& seg) {
    if (seg.empty()) {
        return;
    }
    if (seg.size() == 1) {
        points.push_back(seg.front());
        return;
    }

    for (size_t i = 0; i + 1 < seg.size(); ++i) {
        // 使用全局 sample_index 轮转采样比例和偏移量，避免每个 step 都生成同样形态的漂移。
        const size_t sample_index = points.size() + i;
        const double ratio =
            kOnRouteSampleRatios[sample_index % (sizeof(kOnRouteSampleRatios) / sizeof(kOnRouteSampleRatios[0]))];
        const double offset_meters =
            kOnRouteOffsetsMeters[sample_index % (sizeof(kOnRouteOffsetsMeters) / sizeof(kOnRouteOffsetsMeters[0]))];
        points.push_back(OffsetPointAcrossSegment(
            InterpolateOnSegment(seg[i], seg[i + 1], ratio),
            seg[i],
            seg[i + 1],
            offset_meters));
    }
}

/**
 * 从导航 .data 文件中解析路线 step，展开为按 step 分组的经纬度点。
 * 同时兼容 Route::toJsonString() 的 p 数组格式和 navsimple 原始 p 字符串格式。
 *
 * @param data_file_path 路线数据文件路径列表，相对模拟器 cache 目录。
 * @param routes 输出按文件分组的路线 step 和文件终点。
 * @return 至少解析到一个有效路线点时返回 true。
 */
bool LoadNaviSegments(const std::vector<std::string>& data_file_path,
                      std::vector<NaviRouteData>& routes) {
    bool has_valid_point = false;
    const std::string runtime_cache = GetRuntimeBdMapCacheDir();

    for (const auto& path : data_file_path) {
        std::string file_path =
            (runtime_cache.empty() ? std::string(kNaviCacheDir) : runtime_cache + "/") + path;
        fprintf(stderr, "[Navi] NaviSimulationData file_path=%s\n", file_path.c_str());
        FILE* f = fopen(file_path.c_str(), "r");
        if (!f) {
            return false;
        }
        fprintf(stderr, "[Navi] NaviSimulationData use file_path=%s\n", file_path.c_str());
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        std::string buf(sz, '\0');
        fread(&buf[0], 1, sz, f);
        fclose(f);

        json::cJSON* root = json::cJSON_Parse(buf.c_str());
        if (!root) {
            return false;
        }

        json::cJSON* steps = json::cJSON_GetObjectItem(root, "s");
        if (!steps || steps->type != cJSON_Array) { json::cJSON_Delete(root); return false; }

        bool has_route_end = false;
        NaviRouteData route_data;
        int n = json::cJSON_GetArraySize(steps);
        for (int i = 0; i < n; i++) {
            json::cJSON* step = json::cJSON_GetArrayItem(steps, i);
            if (!step) continue;
            json::cJSON* dir_item = json::cJSON_GetObjectItem(step, "dir");
            const double step_dir = dir_item ? dir_item->valuedouble : -1.0;
            json::cJSON* p_item = json::cJSON_GetObjectItem(step, "p");
            if (!p_item) continue;

            std::vector<NaviPoint> seg;
            if (p_item->type == cJSON_Array) {
                // 兼容 Route::toJsonString() 序列化后的 p 数组格式：
                // "p": [{"lat": 40104170, "lng": 116313150, ...}, ...]
                // 此格式已经是展开后的坐标点对象，复用 Location(jsonStr) 统一解析 lat/lng/alt/dir/spe/con/tim。
                int p_count = json::cJSON_GetArraySize(p_item);
                for (int j = 0; j < p_count; j++) {
                    json::cJSON* point = json::cJSON_GetArrayItem(p_item, j);
                    if (!point) continue;
                    char* point_json = json::cJSON_PrintUnformatted(point);
                    if (!point_json) continue;
                    baidu::rtos_map::navi::location::Location loc{std::string(point_json)};
                    cJSON_free(point_json);
                    seg.push_back({loc.getLongitude(), loc.getLatitude(), step_dir * 1.0});
                }
            } else if (p_item->valuestring) {
                // 兼容原始 navsimple .data 的 p 字符串格式：
                // "p": "lng0,lat0;dlng1,dlat1;..."
                // 首点是 ×1e6 绝对坐标，后续点为 offset；这里统一还原成真实经纬度。
                std::string path_str(p_item->valuestring);
                std::stringstream ss(path_str);
                std::string token;
                int cur_lng = 0, cur_lat = 0;
                bool is_first = true;
                while (std::getline(ss, token, ';')) {
                    auto comma = token.find(',');
                    if (comma == std::string::npos) continue;
                    int dlng = std::stoi(token.substr(0, comma));
                    int dlat = std::stoi(token.substr(comma + 1));
                    if (is_first) {
                        cur_lng = dlng; cur_lat = dlat;
                        is_first = false;
                    } else {
                        cur_lng += dlng; cur_lat += dlat;
                    }
                    seg.push_back({cur_lng / kCoordinateScale, cur_lat / kCoordinateScale, step_dir});
                }
            }
            if (seg.empty()) continue;

            route_data.segments.push_back(seg);
            // 当前文件最后一个有效 step 的末点就是该路线文件终点。
            route_data.route_end = seg.back();
            has_route_end = true;
            has_valid_point = true;
        }
        if (has_route_end) {
            routes.push_back(route_data);
        }
        json::cJSON_Delete(root);
    }
    return has_valid_point;
}

std::string GetRuntimeBdMapCacheDir() {
    std::string appCache = baidu::rtos_map::base::BaseApi::GetInstance()->GetAppCachePath();
    if (!appCache.empty()) {
        return appCache;
    }
#if defined(_WIN32)
    char modulePath[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return "";
    }
    std::string exePath(modulePath, len);
    size_t pos = exePath.find_last_of("\\/");
    if (pos == std::string::npos) {
        return "";
    }
    return exePath.substr(0, pos) + "/app/bd_map/" MAPSDK_PACKAGE_NAME "/cache";
#elif defined(__APPLE__)
    char path[PATH_MAX] = {0};
    uint32_t size = sizeof(path);
    if (_NSGetExecutablePath(path, &size) != 0) {
        return "";
    }
    char resolved[PATH_MAX] = {0};
    if (realpath(path, resolved) == nullptr) {
        return "";
    }
    std::string exePath(resolved);
    size_t pos = exePath.find_last_of('/');
    if (pos == std::string::npos) {
        return "";
    }
    return exePath.substr(0, pos) + "/app/bd_map/" MAPSDK_PACKAGE_NAME "/cache";
#else
    char path[PATH_MAX] = {0};
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len <= 0) {
        return "";
    }
    path[len] = '\0';
    std::string exePath(path);
    size_t pos = exePath.find_last_of('/');
    if (pos == std::string::npos) {
        return "";
    }
    return exePath.substr(0, pos) + "/app/bd_map/" MAPSDK_PACKAGE_NAME "/cache";
#endif
}

constexpr double kMaxNaviSimPointIntervalM = 6.0;

double HaversineDistanceM(double lng1, double lat1, double lng2, double lat2) {
    constexpr double kDegToRad = M_PI / 180.0;
    const double phi1 = lat1 * kDegToRad;
    const double phi2 = lat2 * kDegToRad;
    const double dphi = (lat2 - lat1) * kDegToRad;
    const double dlambda = (lng2 - lng1) * kDegToRad;
    const double a = std::sin(dphi * 0.5) * std::sin(dphi * 0.5)
        + std::cos(phi1) * std::cos(phi2) * std::sin(dlambda * 0.5) * std::sin(dlambda * 0.5);
    const double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
    return 6371000.0 * c;
}

double ComputeBearingDeg(double lng1, double lat1, double lng2, double lat2) {
    constexpr double kDegToRad = M_PI / 180.0;
    const double phi1 = lat1 * kDegToRad;
    const double phi2 = lat2 * kDegToRad;
    const double dlambda = (lng2 - lng1) * kDegToRad;
    const double y = std::sin(dlambda) * std::cos(phi2);
    const double x = std::cos(phi1) * std::sin(phi2) - std::sin(phi1) * std::cos(phi2) * std::cos(dlambda);
    double bearing = std::atan2(y, x) * 180.0 / M_PI;
    if (bearing < 0.0) {
        bearing += 360.0;
    }
    return bearing;
}

bool IsSameNaviPoint(const NaviPoint& a, const NaviPoint& b) {
    return std::fabs(a.lng - b.lng) < 1e-8 && std::fabs(a.lat - b.lat) < 1e-8;
}

void AppendNaviPoint(std::vector<NaviPoint>& points, const NaviPoint& point) {
    if (!points.empty() && IsSameNaviPoint(points.back(), point)) {
        return;
    }
    points.push_back(point);
}

std::vector<NaviPoint> DensifyNaviPoints(const std::vector<NaviPoint>& src, double max_interval_m) {
    if (src.size() < 2 || max_interval_m <= 0.0) {
        return src;
    }

    std::vector<NaviPoint> out;
    out.reserve(src.size() * 4);
    out.push_back(src.front());

    for (size_t i = 1; i < src.size(); ++i) {
        const NaviPoint& from = src[i - 1];
        const NaviPoint& to = src[i];
        const double dist_m = HaversineDistanceM(from.lng, from.lat, to.lng, to.lat);
        const int insert_count = static_cast<int>(dist_m / max_interval_m);
        const double segment_bearing = ComputeBearingDeg(from.lng, from.lat, to.lng, to.lat);

        for (int seg = 1; seg <= insert_count; ++seg) {
            const double t = static_cast<double>(seg) / static_cast<double>(insert_count + 1);
            NaviPoint mid;
            mid.lng = from.lng + (to.lng - from.lng) * t;
            mid.lat = from.lat + (to.lat - from.lat) * t;
            if (from.dir >= 0.0 && to.dir >= 0.0) {
                double delta = to.dir - from.dir;
                while (delta > 180.0) {
                    delta -= 360.0;
                }
                while (delta < -180.0) {
                    delta += 360.0;
                }
                mid.dir = from.dir + delta * t;
            } else {
                mid.dir = segment_bearing;
            }
            out.push_back(mid);
        }

        NaviPoint end = to;
        if (end.dir < 0.0) {
            end.dir = segment_bearing;
        }
        out.push_back(end);
    }

    return out;
}

} // namespace

/**
 * 生成标准导航模拟点。
 *
 * 每个 step 取起点、中点、倒数第二个点，并在每个路线文件后补该文件终点。
 */
std::vector<NaviPoint> navi_simulation_data(const std::vector<std::string>& data_file_path) {
    std::vector<NaviRouteData> routes;
    if (!LoadNaviSegments(data_file_path, routes)) {
        return {};
    }

    std::vector<NaviPoint> points;
    for (const auto& route : routes) {
        for (const auto& seg : route.segments) {
            // 起点。
            points.push_back(seg.front());
            // 中间点。
            if (seg.size() > 2) {
                points.push_back(seg[seg.size() / 2]);
            }
            // 终点：取倒数第二个点，避免直接落到 step 的最后一个边界点。
            if (seg.size() > 1) {
                points.push_back(seg[seg.size() - 2]);
            }
        }
        points.push_back(route.route_end);
    }
    return points;
}

std::vector<NaviPoint> navi_on_route_simulation_data(const std::vector<std::string>& data_file_path) {
    std::vector<NaviRouteData> routes;
    if (!LoadNaviSegments(data_file_path, routes)) {
        return {};
    }

    std::vector<NaviPoint> points;
    for (const auto& route : routes) {
        for (const auto& seg : route.segments) {
            AppendOnRouteSamples(points, seg);
        }
        points.push_back(route.route_end);
    }
    fprintf(stderr, "[Navi] NaviOnRouteSimulationData total=%zu\n", points.size());
    return points;
}

std::vector<NaviPoint> navi_yawing_simulation_data(const std::vector<std::string>& data_file_path,
                                                   double yawing_start_ratio) {
    std::vector<NaviPoint> points = navi_simulation_data(data_file_path);

    if (yawing_start_ratio < 0.0) {
        yawing_start_ratio = 0.0;
    } else if (yawing_start_ratio > 1.0) {
        yawing_start_ratio = 1.0;
    }

    const size_t yawing_start = static_cast<size_t>(points.size() * yawing_start_ratio);
    if (yawing_start >= points.size()) {
        return points;
    }

    // 在偏航起点附近估算经纬度方向米制比例，把固定偏航距离换算成经纬度偏移。
    const double lat_rad = points[yawing_start].lat * M_PI / 180.0;
    const double meters_per_degree_lng = kMetersPerDegreeLat * std::max(kMinLongitudeScaleCos, std::cos(lat_rad));
    const double lng_offset = kYawingOffsetMeters / meters_per_degree_lng;
    const double lat_offset = kYawingOffsetMeters / kMetersPerDegreeLat;

    fprintf(stderr,
            "[Navi] NaviYawingSimulationData start=%zu ratio=%.2f total=%zu offset=%.1fm\n",
            yawing_start,
            yawing_start_ratio,
            points.size(),
            kYawingOffsetMeters);

    // 间隔偏移而不是连续偏移，保留部分原始点用于观察偏航前后的轨迹切换。
    for (size_t i = yawing_start; i < points.size(); i += kYawingOffsetStride) {
        points[i].lng += lng_offset;
        points[i].lat += lat_offset;
    }

    return points;
}

std::vector<NaviPoint> navi_simulation_data(
    const std::vector<std::string>& data_file_path,
    double max_interval_m) {
    std::vector<NaviPoint> points;
    const std::string runtime_cache = GetRuntimeBdMapCacheDir();

    for (const auto& path : data_file_path) {
        std::vector<std::string> candidate_paths;
        if (!runtime_cache.empty()) {
            candidate_paths.push_back(runtime_cache + "/" + path);
        }
        // 兼容旧目录结构（开发机 build 目录直跑）
        candidate_paths.push_back("build/app/bd_map/" MAPSDK_PACKAGE_NAME "/cache/" + path);

        FILE* f = nullptr;
        std::string selected_path;
        for (const auto& file_path : candidate_paths) {
            fprintf(stderr, "[Navi] NaviSimulationData try file_path=%s\n", file_path.c_str());
            f = fopen(file_path.c_str(), "r");
            if (f) {
                selected_path = file_path;
                break;
            }
        }
        if (!f) {
            fprintf(stderr, "[Navi] NaviSimulationData file not found: %s\n", path.c_str());
            return points;
        }
        fprintf(stderr, "[Navi] NaviSimulationData use file_path=%s\n", selected_path.c_str());
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        std::string buf(sz, '\0');
        fread(&buf[0], 1, sz, f);
        fclose(f);

        json::cJSON* root = json::cJSON_Parse(buf.c_str());
        if (!root) {
            return points;
        }

        json::cJSON* steps = json::cJSON_GetObjectItem(root, "s");
        if (!steps || steps->type != cJSON_Array) { json::cJSON_Delete(root); return points; }

        int n = json::cJSON_GetArraySize(steps);
        for (int i = 0; i < n; i++) {
            json::cJSON* step = json::cJSON_GetArrayItem(steps, i);
            if (!step) continue;
            json::cJSON* dir_item = json::cJSON_GetObjectItem(step, "dir");
            const double step_dir = dir_item ? dir_item->valuedouble : -1.0;
            json::cJSON* p_item = json::cJSON_GetObjectItem(step, "p");
            if (!p_item) continue;

            std::vector<NaviPoint> seg;
            if (p_item->type == cJSON_Array) {
                // 兼容 Route::toJsonString() 序列化后的 p 数组格式：
                // "p": [{"lat": 40104170, "lng": 116313150, ...}, ...]
                // 此格式已经是展开后的坐标点对象，复用 Location(jsonStr) 统一解析 lat/lng/alt/dir/spe/con/tim。
                int p_count = json::cJSON_GetArraySize(p_item);
                for (int j = 0; j < p_count; j++) {
                    json::cJSON* point = json::cJSON_GetArrayItem(p_item, j);
                    if (!point) continue;
                    char* point_json = json::cJSON_PrintUnformatted(point);
                    if (!point_json) continue;
                    baidu::rtos_map::navi::location::Location loc{std::string(point_json)};
                    cJSON_free(point_json);
                    seg.push_back({loc.getLongitude(), loc.getLatitude(), step_dir * 1.0});
                }
            } else if (p_item->valuestring) {
                // 兼容原始 navsimple .data 的 p 字符串格式：
                // "p": "lng0,lat0;dlng1,dlat1;..."
                // 首点是 ×1e6 绝对坐标，后续点为 offset；这里统一还原成真实经纬度。
                std::string path_str(p_item->valuestring);
                std::stringstream ss(path_str);
                std::string token;
                int cur_lng = 0, cur_lat = 0;
                bool is_first = true;
                while (std::getline(ss, token, ';')) {
                    auto comma = token.find(',');
                    if (comma == std::string::npos) continue;
                    int dlng = std::stoi(token.substr(0, comma));
                    int dlat = std::stoi(token.substr(comma + 1));
                    if (is_first) {
                        cur_lng = dlng; cur_lat = dlat;
                        is_first = false;
                    } else {
                        cur_lng += dlng; cur_lat += dlat;
                    }
                    seg.push_back({cur_lng / kCoordinateScale, cur_lat / kCoordinateScale, step_dir});
                }
            }
            for (const auto& point : seg) {
                AppendNaviPoint(points, point);
            }
        }
        json::cJSON_Delete(root);
    }
    if (points.size() < 2) {
        return points;
    }
    const double interval_m = max_interval_m > 0.0 ? max_interval_m : kMaxNaviSimPointIntervalM;
    return DensifyNaviPoints(points, interval_m);
}
