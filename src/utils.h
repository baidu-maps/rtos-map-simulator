#pragma once

#include <string>
#include <vector>
#include "cJSON.h"

/**
 * 模拟导航采样点。
 */
struct NaviPoint {
    double lng{0.0};  // 经度。
    double lat{0.0};  // 纬度。
    double dir{0.0};  // 转向角。
};

/**
 * 生成沿路线行驶的标准导航模拟点序列。
 * 每个 step 取起点、中点、倒数第二个点，并在每个路线文件后追加该文件终点。
 *
 * @param data_file_path 路线数据文件路径列表。
 */
std::vector<NaviPoint> navi_simulation_data(const std::vector<std::string>& data_file_path);

/**
 * 生成沿路线行驶的导航模拟点序列，并按 max_interval_m 对相邻点做插值加密。
 *
 * @param data_file_path 路线数据文件路径列表。
 * @param max_interval_m 相邻采样点最大间距，单位米；超过该间距会线性插入中间点。
 */
std::vector<NaviPoint> navi_simulation_data(
    const std::vector<std::string>& data_file_path,
    double max_interval_m);

/**
 * 生成贴路线的导航模拟点序列。
 * 采样点带少量横向偏移；偏移量远小于偏航阈值，绑路引擎仍会投影回路线。
 *
 * @param data_file_path 路线数据文件路径列表。
 */
std::vector<NaviPoint> navi_on_route_simulation_data(const std::vector<std::string>& data_file_path);

/**
 * 生成偏航导航模拟点序列。
 *
 * @param data_file_path 路线数据文件路径列表。
 * @param yawing_start_ratio 偏航起始位置占路线进度比例，取值范围为 0 到 1。
 */
std::vector<NaviPoint> navi_yawing_simulation_data(const std::vector<std::string>& data_file_path,
                                                   double yawing_start_ratio);
