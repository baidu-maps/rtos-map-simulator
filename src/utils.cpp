#include "utils.h"

#include "base/memory/v_memory.h"
#include "navi/location.h"

#include <cstdio>
#include <sstream>

namespace json = baidu::rtos_map::utils;

std::vector<NaviPoint> navi_simulation_data(const std::vector<std::string>& data_file_path) {
    std::vector<NaviPoint> points;

    for (const auto& path : data_file_path) {
        std::string file_path = "build/app/bd_map/com.baidu.BaiduMap/cache/" + path;
        fprintf(stderr, "[Navi] NaviSimulationData file_path=%s\n", file_path.c_str());
        FILE* f = fopen(file_path.c_str(), "r");
        if (!f) {
            return points;
        }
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

        bool has_route_end = false;
        NaviPoint route_end;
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
                    V_cjson_free(point_json);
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
                    seg.push_back({cur_lng / 1000000.0, cur_lat / 1000000.0, step_dir});
                }
            }
            if (seg.empty()) continue;

            // 起点
            points.push_back(seg.front());
            // 中间点
            if (seg.size() > 2)
                points.push_back(seg[seg.size() / 2]);
            // 终点：取倒数第二个点，避免直接落到 step 的最后一个边界点
            if (seg.size() > 1)
                points.push_back(seg[seg.size() - 2]);
            route_end = seg.back();
            has_route_end = true;
        }
        if (has_route_end) {
            points.push_back(route_end);
        }
        json::cJSON_Delete(root);
    }
    return points;
}
