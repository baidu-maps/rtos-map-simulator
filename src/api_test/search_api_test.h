#ifndef SEARCH_API_TEST_H
#define SEARCH_API_TEST_H

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>
#include <iostream>

#include "search/search_api.h"
#include "search/common/search_error_code.h"
#include "search/common/coordinate.h"
#include "search/model/poi_search_option.h"
#include "search/model/route_search_option.h"
#include "search/model/guidebook_search_option.h"

#include "test_common.h"
using namespace baidu_search;
using namespace baidu::rtos_map;
using namespace baidu::rtos_map::utils;

static void PrintPoiSearchSummary(const PoiSearchResult *result) {
    if (!result) {
        LOG_FMT("poi result is null");
        return;
    }
    LOG_FMT("poi pages total=%d current=%d total_count=%d current_count=%d list_size=%zu",
            result->totalPageNum, result->curPageIndex, result->totalPOINum,
            result->curPOINum, result->poiInfoList.size());
    for (size_t i = 0; i < result->poiInfoList.size(); ++i) {
        const auto &poi = result->poiInfoList[i];
        LOG_FMT("poi[%zu] name=%s uid=%s", i, poi.name.c_str(), poi.uid.c_str());
    }
}

static void PrintPoiDetailSearchSummary(const PoiDetailSearchResult *result) {
    if (!result) {
        LOG_FMT("poi detail result is null");
        return;
    }
    LOG_FMT("poi detail total_count=%d list_size=%zu",
            result->totalPOINum, result->poiInfoList.size());
    for (size_t i = 0; i < result->poiInfoList.size(); ++i) {
        const auto &poi = result->poiInfoList[i];
        LOG_FMT("poi_detail[%zu] name=%s uid=%s", i, poi.name.c_str(), poi.uid.c_str());
    }
}

// ─────────────────────────────────────────────────────────────
//  WalkPlanListSearch：根据 GuideBook 返回的 pb_url 拉取路书 PB
// ─────────────────────────────────────────────────────────────
static int test_WalkPlanListSearch(const std::string &pb_url) {
    if (pb_url.empty()) {
        LOG_FMT("pb_url is empty");
        return 1;
    }

    WalkPlanPbUrlSearchOption option;
    option.walkplan_pb_url = pb_url;

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteWalkPlanListSearch(
        option,
        [&cb_return, &gate](void *, std::vector<WalkPlanSearchResult> *result,
                            SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            const size_t result_count = result ? result->size() : 0;
            LOG_FMT("WalkPlanListSearch error_code=%d result_count=%zu json_size=%zu",
                    ec, result_count, json.size());        
            PrintPrettyJson(json);        
            if (result && !result->empty()) {
                const WalkPlanSearchResult &first = result->front();
                LOG_FMT("first.resultType=%d resultError=%d routes=%zu",
                        first.resultType, first.resultError, first.routes.size());
                if (!first.routes.empty()) {
                    const WalkPlanRoute &route = first.routes.front();
                    LOG_FMT("first.route distance=%d duration=%d legs=%zu",
                            route.distance, route.duration, route.legs.size());
                }
            }
            cb_return = (ec == 0 && result && !result->empty()) ? 0 : 1;
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("WalkPlanListSearch timeout");
        return 1;
    }
    return cb_return;

}

static int test_GuideBookListSearch(const int& c, const int& city_id,
                                     const int& current_index, const int& current_num,
                                     const int& max_distance) {
    // API接口测试
    GuideBookListSearchOption option;

    option.business = 101;
    option.c = c;
    option.city_id = city_id;
    // // option.cuid = "D1CCC051D5CE881846B24D0EA39F0C82|H004EEAER3Q";  // 原始 | 字符. huawei_lite_watch_device_id
    // option.current_index = current_index;
    option.current_num = 20;                                 // 有极限的
    // option.rb_from = rb_from;
    option.loc_x = ll_to_mc_x_Double(118.787981,32.070613);
    option.loc_y = ll_to_mc_y_Double(118.787981,32.070613);
    // option.sv = "1.1.1";
    option.tab_id = 1;
    option.max_distance = max_distance;
    option.pt = Coordinate(39.907217, 116.382809);


    LOG_FMT("c定位城市 = %d city_id = %d current_num = %d", option.c, option.city_id, option.current_num);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().GuideBookListSearch(
        option,
        [&cb_return, &gate](void *, GuideBookListSearchResult *result_placeholder,
                             SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("error_code=%d", ec);
            {
                cJSON *parsed = cJSON_Parse(json.c_str());
                if (parsed) {
                    LOG_FMT("LOREAL json size: %zu", json.size());
                    char *pretty = cJSON_Print(parsed);
                    LOG_FMT("rawJson=\n%s", pretty ? pretty : "(null)");
                    // 根据 json 内的 err_no 是否为 0 进行判定
                    cJSON *err_no_item = cJSON_GetObjectItem(parsed, "err_no");
                    if (err_no_item && err_no_item->type == cJSON_Number) {
                        int err_no = err_no_item->valueint;
                        LOG_FMT("err_no=%d", err_no);
                        cb_return = (err_no == 0) ? 0 : 1;

                        LOG_FMT("result = %d", result_placeholder == nullptr);

                        cJSON *data_item = cJSON_GetObjectItem(parsed, "data");
                        if (data_item) {
                            cJSON *city_name_item = cJSON_GetObjectItem(data_item, "city_name");
                            cJSON *city_id_item = cJSON_GetObjectItem(data_item, "city_id");
                            cJSON *guidebook_item = cJSON_GetObjectItem(data_item, "guidebook");

                            if (city_name_item && city_name_item->type == cJSON_String) {
                                LOG_FMT("city_name=%s", city_name_item->valuestring);
                            }
                            if (city_id_item && city_id_item->type == cJSON_Number) {
                                LOG_FMT("city_id=%d", city_id_item->valueint);
                            }
                            if (guidebook_item && guidebook_item->type == cJSON_Array) {
                                int guidebook_count = cJSON_GetArraySize(guidebook_item);
                                LOG_FMT("guidebook_count=%d", guidebook_count);

                                size_t target_walkplan_index = 10; // -1 即不需要保存
                                size_t current_index = 0;
                                cJSON *sub_item = nullptr;
                                cJSON_ArrayForEach(sub_item, guidebook_item) {
                                    // sub_item 代表当前遍历到的 guidebook 数组内部的单个 {} 对象
                                    cJSON *name_node = cJSON_GetObjectItem(sub_item, "name");
                                    cJSON *distance_node = cJSON_GetObjectItem(sub_item, "distance");
                                    cJSON *pb_url_node = cJSON_GetObjectItem(sub_item, "pb_url");
                                    // 打印提取出来的字段值
                                    if (name_node && name_node->type == cJSON_String) {
                                        LOG_FMT("ncaa -> name=%s", name_node->valuestring);
                                    }
                                    if (pb_url_node && pb_url_node->type == cJSON_String) {
                                        LOG_FMT("ncaa -> pb_url=%s", pb_url_node->valuestring);
                                        if (target_walkplan_index == current_index) {
                                            const int walkplan_ret = test_WalkPlanListSearch(pb_url_node->valuestring);
                                            LOG_FMT("WalkPlanListSearch result=%d", walkplan_ret);
                                            if (walkplan_ret != 0) {
                                                cb_return = walkplan_ret;
                                            }
                                        }
                                    }
                                    current_index ++;
                                }
                            }
                        }
                    } else {
                        LOG_FMT("err_no field not found or not a number");
                        cb_return = 1;
                    }
                    std::free(pretty);
                    cJSON_Delete(parsed);
                } else {
                    LOG_FMT("json parse failed %s", json.c_str());
                    cb_return = 1;
                }
                gate.notify();
            }
        });
    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    } else {
        LOG_FMT("ok");
        return cb_return;
    }
    return 1;
}

// ─────────────────────────────────────────────────────────────
//  批量测试 GuideBookListSearch（20个测试用例）
//  从 BaiduMap_cityCode_1102.txt 随机选择城市
//  current_index 必须小于 current_num
// ─────────────────────────────────────────────────────────────
static int test_GuideBookListSearch_Batch() {
    struct TestCase {
        int c;             // 定位城市
        int city_id;       // 筛选城市, 其实不起作用
        int current_index; // 起始索引 
        int current_num;   // 返回的数量
        int max_distance;  // 最大距离
    };

    std::vector<TestCase> test_cases = {
        {36, 131, 0, 5, 10000},    // 兰州市
        {48, 131, 0, 10, 10000},    // 哈尔滨市
        {53, 131, 0, 7, 10000},    // 长春市
        {58, 131, 0, 8, 10000},    // 沈阳市
        {75, 131, 0, 9, 5000},    // 成都市
        {92, 131, 0, 1, 5000},    // 乌鲁木齐市
        {100, 131, 0, 2, 5000},   // 拉萨市
        {104, 131, 0, 3, 5000},   // 昆明市
        {131, 131, 0, 4, 5000},   // 北京市
        {132, 131, 0, 30, 5000},   // 重庆市
        {150, 131, 0, 6, 5000},   // 石家庄市
        {158, 131, 0, 7, 5000},   // 长沙市
        {163, 131, 0, 8, 5000},   // 南昌市
        {179, 131, 0, 9, 5000},   // 杭州市
        {185, 131, 0, 10, 5000},   // 淄博市
        {224, 131, 0, 01, 5000},   // 苏州市
        {257, 131, 0, 03, 5000},   // 广州市
        {288, 131, 0, 99, 5000},   // 济南市
        {289, 131, 0, 1, 5000},   // 上海市
        {315, 131, 0, 5, 5000}    // 南京市

    };

    LOG_FMT("===== 开始批量测试 GuideBookListSearch（共 %zu 个用例） =====", test_cases.size());

    int success_count = 0;
    int fail_count = 0;

    for (size_t i = 0; i < test_cases.size(); ++i) {
        const auto& tc = test_cases[i];
        LOG_FMT("[Test %02zu] c=%d, city_id=%d, current_index=%d, current_num=%d, max_distance=%d", 
                     i + 1, tc.c, tc.city_id, tc.current_index, tc.current_num, tc.max_distance);

        int result = test_GuideBookListSearch(tc.c, tc.city_id, tc.current_index, tc.current_num, tc.max_distance);
        if (result == 0) {
            success_count++;
            LOG_FMT("[Test %02zu] 成功", i + 1);
        } else {
            fail_count++;
            LOG_FMT("[Test %02zu] 失败 (result=%d)", i + 1, result);
        }
    }
    LOG_FMT("===== 批量测试完成 =====");
    LOG_FMT("成功: %d, 失败: %d", success_count, fail_count);

    return fail_count == 0 ? 0 : 1;
}

// ─────────────────────────────────────────────────────────────
//  POI 城市搜索
// ─────────────────────────────────────────────────────────────
static int test_PoiCitySearch(const std::string &keyword, const std::string &city, 
                              int pageIndex, int pageSize, bool isCityLimit) {
    PoiCitySearchOption option;
    option.keyword = keyword;
    option.city = city;
    option.pageIndex = pageIndex;
    option.pageSize = pageSize;
    option.isCityLimit = isCityLimit;

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().PoiCitySearch(
        option,
        [&cb_return, &gate](void *, PoiSearchResult *result,
                             SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("error_code=%d", ec);
            LOG_FMT("ncaa result->curPageIndex = %d", result->curPageIndex);
            PrintPrettyJson(json);
            if (ec == 0) {
                PrintPoiSearchSummary(result);
                cb_return = 0;
            } else {
                cb_return = 1;
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  POI 周边搜索
// ─────────────────────────────────────────────────────────────
static int test_PoiNearbySearch(const std::vector<std::string> &keywords, 
                                const double lat, const double lon, const int radius,const bool isRadiusLimit) {
    PoiNearbySearchOption option;
    // 关键字 和 经纬度 必选
    option.keywords = keywords;
    option.location = Coordinate(lat, lon);  
    option.radius = radius;
    option.pageIndex = 0;
    option.pageSize = 10;
    option.isRadiusLimit = isRadiusLimit;

    LOG_FMT("keywords=[%s], location=(%.6f,%.6f), radius=%dm",
            option.keywords[0].c_str(), option.location.latitude, option.location.longitude, option.radius);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().PoiNearbySearch(
        option,
        [&cb_return, &gate](void *, PoiSearchResult *result, 
                             SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("ncaa error_code=%d", ec);
            if (ec == 0) {
                cb_return = 0;
                PrintPoiSearchSummary(result);
            } else {
                LOG_FMT("json parse failed");
                PrintPrettyJson(json);
                cb_return = 1;
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  POI 矩形范围搜索
// ─────────────────────────────────────────────────────────────
static int test_PoiBoundSearch(const std::vector<std::string>& keywords,
                               double lat1, double lon1, double lat2, double lon2) {
    PoiBoundSearchOption option;
    option.keywords = keywords;
    option.leftBottom = Coordinate(lat1, lon1);
    option.rightTop = Coordinate(lat2, lon2);
    option.pageIndex = 0;
    option.pageSize = 10;

    LOG_FMT("keywords=[%s], bound=(%.6f,%.6f)-(%.6f,%.6f)",
            option.keywords[0].c_str(),
            option.leftBottom.latitude, option.leftBottom.longitude,
            option.rightTop.latitude, option.rightTop.longitude);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().PoiBoundSearch(
        option,
        [&cb_return, &gate](void *, PoiSearchResult *result,
                             SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("ncaa error_code=%d", ec);
            if (ec == 0) {
                cb_return = 0;
                PrintPoiSearchSummary(result);
            } else {
                cb_return = 1;
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  POI 详情搜索
// ─────────────────────────────────────────────────────────────
static int test_PoiDetailSearch(const std::vector<std::string>& poiUIDs, int scope) {
    PoiDetailSearchOption option;
    option.poiUIDs = poiUIDs;
    option.scope = static_cast<POI_SEARCH_SCOPE_TYPE>(scope);

    LOG_FMT("poiUIDs count=%zu, scope=%d", option.poiUIDs.size(), scope);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().PoiDetailSearch(
        option,
        [&cb_return, &gate](void *, PoiDetailSearchResult *result,
                             SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("error_code=%d", ec);
            if (ec == 0) {
                cb_return = 0;
                PrintPoiDetailSearchSummary(result);
                PrintPrettyJson(json);
            } else {
                LOG_FMT("poi detail sdk parse failed, error_code=%d", ec);
                PrintPrettyJson(json);
                cb_return = 1;
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  步行路线搜索（完整版）
// ─────────────────────────────────────────────────────────────
static int test_RouteWalkingSearch() {
    WalkingSearchOption option;
    option.from.pt = Coordinate(39.992492, 116.338288);
    option.to.pt = Coordinate(39.908074, 116.397571);

    LOG_FMT("from=(%.6f,%.6f), to=(%.6f,%.6f)",
            option.from.pt.latitude, option.from.pt.longitude,
            option.to.pt.latitude, option.to.pt.longitude);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteWalkingSearch(
        option,
        [&cb_return, &gate](void *, WalkingSearchResult *result,
                            SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("ncaa error_code=%d", ec);
            if (ec == 0) {
                cb_return = 0;
                const size_t route_count = result ? result->routes.size() : 0;
                LOG_FMT("route_count=%zu json_size=%zu", route_count, json.size());
                // PrintPrettyJson(json);
                if (result && !result->routes.empty() && result->routes.front()) {
                    const auto &route = result->routes.front();
                    LOG_FMT("first.route distance=%d duration=%dd %dh %dm %ds steps=%zu",
                            route->distance, route->duration.dates, route->duration.hours,
                            route->duration.minutes, route->duration.seconds, route->steps.size());
                }
            } else {
                cb_return = 1;
                LOG_FMT("failed, json_size=%zu", json.size());
                PrintPrettyJson(json);
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  骑行路线搜索（完整版）
// ─────────────────────────────────────────────────────────────
static int test_RouteRidingSearch() {
    RidingSearchOption option;
    option.from.pt = Coordinate(39.992492, 116.338288);
    option.to.pt = Coordinate(39.908074, 116.397571);
    option.ridingType = 0; // 骑行类型（0：普通骑行，1：电动车骑行），默认是普通骑行

    LOG_FMT("from=(%.6f,%.6f), to=(%.6f,%.6f), ridingType=%d",
            option.from.pt.latitude, option.from.pt.longitude,
            option.to.pt.latitude, option.to.pt.longitude,
            option.ridingType);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteRidingSearch(
        option,
        [&cb_return, &gate](void *, RidingSearchResult *result,
                            SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("ncaa error_code=%d", ec);
            if (ec == 0) {
                cb_return = 0;
                const size_t route_count = result ? result->routes.size() : 0;
                LOG_FMT("route_count=%zu json_size=%zu", route_count, json.size());
                // PrintPrettyJson(json);
                if (result && !result->routes.empty() && result->routes.front()) {
                    const auto &route = result->routes.front();
                    LOG_FMT("first.route distance=%d duration=%dd %dh %dm %ds steps=%zu",
                            route->distance, route->duration.dates, route->duration.hours,
                            route->duration.minutes, route->duration.seconds, route->steps.size());
                }
            } else {
                cb_return = 1;
                LOG_FMT("failed, json_size=%zu", json.size());
                PrintPrettyJson(json);
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  公交路线搜索（完整版）
// ─────────────────────────────────────────────────────────────
static int test_RouteTransitSearch() {
    TransitSearchOption option;
    option.from.pt = Coordinate(39.992492, 116.338288);
    option.to.pt = Coordinate(39.908074, 116.397571);
    option.city = "北京";
    option.transitPolicy = static_cast<TransitPolicy>(3);

    LOG_FMT("city=%s, from=(%.6f,%.6f), to=(%.6f,%.6f)",
            option.city.c_str(),
            option.from.pt.latitude, option.from.pt.longitude,
            option.to.pt.latitude, option.to.pt.longitude);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteTransitSearch(
        option,
        [&cb_return, &gate](void *, TransitSearchResult *result,
                            SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("ncaa error_code=%d", ec);
            if (ec == 0) {
                cb_return = 0;
                const size_t route_count = result ? result->routes.size() : 0;
                LOG_FMT("route_count=%zu json_size=%zu", route_count, json.size());
                // PrintPrettyJson(json);
                if (result && !result->routes.empty() && result->routes.front()) {
                    const auto &route = result->routes.front();
                    LOG_FMT("first.route distance=%d duration=%dd %dh %dm %ds steps=%zu",
                            route->distance, route->duration.dates, route->duration.hours,
                            route->duration.minutes, route->duration.seconds, route->steps.size());
                }
            } else {
                cb_return = 1;
                LOG_FMT("failed, json_size=%zu", json.size());
                PrintPrettyJson(json);
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  步行路线简要搜索
// ─────────────────────────────────────────────────────────────
static int test_RouteSimpleWalkingSearch() {
    WalkingSearchOption option;
    option.from.pt = Coordinate(39.992492, 116.338288);
    option.to.pt = Coordinate(40.015226, 116.383029);
    option.resultNum = 1; // 期望返回的路线条数（步骑行/公交 simplify 生效），默认 1，最大 3

    LOG_FMT("from=(%.6f,%.6f), to=(%.6f,%.6f), resultNum=%d",
            option.from.pt.latitude, option.from.pt.longitude,
            option.to.pt.latitude, option.to.pt.longitude,
            option.resultNum);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteSimpleWalkingSearch(
        option,
        [&cb_return, &gate](void *, WalkingSearchResult *result,
                            SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            if (ec == 0) {
                cb_return = 0;
                const size_t route_count = result ? result->routes.size() : 0;
                LOG_FMT("ncaa 1 error_code=%d route_count=%zu json_size=%zu", ec, route_count, json.size());
                PrintPrettyJson(json);
                if (result && !result->routes.empty() && result->routes.front()) {
                    const auto &route = result->routes.front();
                    LOG_FMT("first.route distance=%d duration=%dd %dh %dm %ds steps=%zu",
                            route->distance, route->duration.dates, route->duration.hours,
                            route->duration.minutes, route->duration.seconds, route->steps.size());
                }
            } else {
                cb_return = 1;
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  骑行路线简要搜索
// ─────────────────────────────────────────────────────────────
static int test_RouteSimpleRidingSearch() {
    RidingSearchOption option;
    option.from.pt = Coordinate(39.992492, 116.338288);
    option.to.pt = Coordinate(39.908074, 116.397571);
    option.resultNum = 2;  // 期望返回的路线条数（步骑行/公交 simplify 生效），默认 1，最大 3
    option.ridingType = 0; // 骑行类型（0：普通骑行，1：电动车骑行），默认是普通骑行

    LOG_FMT("from=(%.6f,%.6f), to=(%.6f,%.6f), ridingType=%d, resultNum=%d",
            option.from.pt.latitude, option.from.pt.longitude,
            option.to.pt.latitude, option.to.pt.longitude,
            option.ridingType, option.resultNum);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteSimpleRidingSearch(
        option,
        [&cb_return, &gate](void *, RidingSearchResult *result,
                            SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            if (ec == 0){
                cb_return = 0;
                const size_t route_count = result ? result->routes.size() : 0;
                LOG_FMT("ncaa 2 error_code=%d route_count=%zu json_size=%zu", ec, route_count, json.size());
                PrintPrettyJson(json);
                if (result && !result->routes.empty() && result->routes.front()) {
                    const auto &route = result->routes.front();
                    LOG_FMT("first.route distance=%d duration=%dd %dh %dm %ds steps=%zu",
                            route->distance, route->duration.dates, route->duration.hours,
                            route->duration.minutes, route->duration.seconds, route->steps.size());
                }
            } else {
                cb_return = 1;
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  公交路线简要搜索
// ─────────────────────────────────────────────────────────────
static int test_RouteSimpleTransitSearch( Coordinate from, 
                                        Coordinate to, const std::string& city, int transitPolicy ) {
    TransitSearchOption option;
    option.from.pt = from;
    option.to.pt = to;
    option.city = city;
    option.resultNum = 1;
    option.transitPolicy = static_cast<TransitPolicy>(transitPolicy);

    LOG_FMT("city=%s, from=(%.6f,%.6f), to=(%.6f,%.6f), resultNum=%d, transitPolicy=%d", 
            option.city.c_str(),
            option.from.pt.latitude, option.from.pt.longitude,
            option.to.pt.latitude, option.to.pt.longitude,
            option.resultNum, option.transitPolicy);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteSimpleTransitSearch(
        option,
        [&cb_return, &gate](void *, TransitSearchResult *result,
                            SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("error_code=%d", ec);
            if (ec == 0) {
                cb_return = 0;
                const size_t route_count = result ? result->routes.size() : 0;
                LOG_FMT("route_count=%zu json_size=%zu", route_count, json.size());
                PrintPrettyJson(json);
                if (result && !result->routes.empty() && result->routes.front()) {
                    const auto &route = result->routes.front();
                    LOG_FMT("first.route distance=%d duration=%dd %dh %dm %ds steps=%zu",
                            route->distance, route->duration.dates, route->duration.hours,
                            route->duration.minutes, route->duration.seconds, route->steps.size());
                }
                // result->print();
            } else {
                cb_return = 1;
                LOG_FMT("failed, json_size=%zu", json.size());
                PrintPrettyJson(json);
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  WalkPlan 跑步路线规划
//  from_kw/to_kw: 关键字(type=2); run_dis_km: 单段距离(km)
// ─────────────────────────────────────────────────────────────
static int test_RouteWalkPlanSearch(const Coordinate& from, const int run_dis) {

    // API接口测试
    WalkPlanSearchOption option;
    // option.from.type = 2;
    // option.from.keyword = "西北旺东路";
    // option.from.keyword2 = "";
    // option.from.xy = "12944333,4845437";

    option.from.type = 2;
    option.from.keyword = "百度大厦C座";
    option.from.keyword2 = "";
    option.from.xy = "12947459,4846464"; // 其实已经失效，xy 由 pt 转换后自动给出
    option.from.pt = from;

    // option.from.type = 1;
    // option.from.keyword = "九龙湖";
    // option.from.keyword2 = "";
    // option.from.xy = "116.300915,40.051819";

    // option.from.type = 2;
    // option.from.keyword = "北京市奥林匹克森林公园";
    // option.from.keyword2 = "";
    // option.from.xy = "";

    // option.from.type = 2;
    // option.from.keyword = "玄武湖景区-玄武门";
    // option.from.keyword2 = "";
    // option.from.xy = ll_to_mcString(118.787981,32.070613);
 
    // option.from.type = 2;
    // option.from.keyword = "玄武湖玄武门";
    // option.from.keyword2 = "";
    // option.from.xy = "13224275,3750510";

    option.to = option.from;      // 目前url参数的 sn和en填一样的，即起点终点保持一致
    option.run_dis = run_dis;     // 跑步距离，km 目前测试最低为2
    option.spath_type = 1;        // 路径类型，1为墨卡托坐标 0为国测局坐标
    option.rp_format = "pb";      // 返回结果格式，目前统一用pb请求

    LOG_FMT("%s → %s  run_dis = %d km, run = %d",
            option.from.keyword.c_str(), option.to.keyword.c_str(), option.run_dis, option.run);

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().RouteWalkPlanSearch(
        option,
        [&cb_return, &gate, &option](void *, WalkPlanSearchResult *result,
                             SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("error_code=%d", ec);
            {
                if (option.rp_format == "json") {
                    PrintPrettyJson(json);
                } else if (option.rp_format == "pb") {
                    LOG_FMT("begin [WalkPlanSearch] result= %d", result != nullptr);
                    // PB 格式：输出解析结果
                    if (result) {
                        // 输出原始 PB 数据大小
                        // if (!result->rawPb.empty()) {
                        //     LOG_FMT("rawPb size: %zu bytes", result->rawPb.size());
                        //     LOG_FMT("rawPb (Hex) =");
                        //     for (size_t i = 0; i < result->rawPb.size(); ++i) {
                        //         // 以两位十六进制大写打印，后面加空格
                        //         std::fprintf(stderr, "%02X ", static_cast<unsigned char>(result->rawPb[i]));
                        //         // 每 16 个字节换一行，方便阅读
                        //         if ((i + 1) % 16 == 0) {
                        //             std::fprintf(stderr, "\n");
                        //         }
                        //     }
                        // } else {
                        //     LOG_FMT("rawPb is empty");
                        // }
                        // result->print();
                        cb_return = 0;
                    } else {
                        LOG_FMT("result is null");
                        cb_return = 1;
                    }
                }
                gate.notify();
            }
        });
    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    } else {
        LOG_FMT("ok");
        return cb_return;
    }
    return 1;
}
// ─────────────────────────────────────────────────────────────
//  GeoCodeSearch：地址地理编码搜索
// ─────────────────────────────────────────────────────────────
static int test_GeoCodeSearch() {
    GeoCodeSearchOption option;
    // option.address = "北京市海淀区上地十街10号";
    // option.address = "北京市宏福苑商业街麦当劳2楼";
    option.address = "南京鱼嘴湿地公园";

    Gate gate;
    int errorCode = -1;
    std::string resultJson;

    SearchApi::GetInstance().GeoCodeSearch(
        option,
        [&](void*, GeoCodeSearchResult*, SEARCH_ERROR_CODE code, const std::string& json) {
            errorCode = static_cast<int>(code);
            resultJson = json;
            LOG_FMT("error_code=%d", errorCode);
            LOG_FMT("json_len=%zu", json.size());
            PrintPrettyJson(json);
            gate.notify();
        });

    if (!gate.wait(10)) {
        LOG_FMT("FAIL: callback timeout");
        return 1;
    }

    if (errorCode != 0) {
        LOG_FMT("FAIL: error_code=%d", errorCode);
        return 1;
    }

    LOG_FMT("PASS");
    return 0;
}

// ─────────────────────────────────────────────────────────────
//  ReverseGeoCodeSearch：坐标反向地理编码搜索
// ─────────────────────────────────────────────────────────────
static int test_ReverseGeoCodeSearch() {
    ReverseGeoCodeSearchOption option;
    option.location = Coordinate(31.974292, 118.665916);  // 鱼嘴公园
    option.extensionsPoi = 1;
    option.radius = 10;

    Gate gate;
    int errorCode = -1;
    std::string resultJson;

    SearchApi::GetInstance().ReverseGeoCodeSearch(
        option,
        [&](void*, ReverseGeoCodeSearchResult*, SEARCH_ERROR_CODE code, const std::string& json) {
            errorCode = static_cast<int>(code);
            resultJson = json;
            LOG_FMT("error_code=%d", errorCode);
            LOG_FMT("json_len=%zu", json.size());
            PrintPrettyJson(json);
            gate.notify();
        });

    if (!gate.wait(10)) {
        LOG_FMT("FAIL: callback timeout");
        return 1;
    }

    if (errorCode != 0) {
        LOG_FMT("FAIL: error_code=%d", errorCode);
        return 1;
    }

    LOG_FMT("PASS");
    return 0;
}

// ─────────────────────────────────────────────────────────────
//  BuslineSearch：公交线路搜索
// ─────────────────────────────────────────────────────────────
static int test_BuslineSearch(const std::string &bus_uid, const std::string &city) {
    BuslineSearchOption option;
    option.city = city;
    option.busLineUid = bus_uid;

    Gate gate;
    int errorCode = -1;
    std::string resultJson;

    SearchApi::GetInstance().BuslineSearch(
        option,
        [&](void*, BuslineSearchResult*, SEARCH_ERROR_CODE code, const std::string& json) {
            errorCode = static_cast<int>(code);
            resultJson = json;
            LOG_FMT("error_code=%d", errorCode);
            LOG_FMT("json_len=%zu", json.size());
            PrintPrettyJson(json);
            gate.notify();
        });

    if (!gate.wait(10)) {
        LOG_FMT("FAIL: callback timeout");
        return 1;
    }
    if (errorCode != 0) {
        LOG_FMT("FAIL: error_code=%d", errorCode);
        return 1;
    }
    return 0;
}

static int test_POI2BuslineSearch(const std::string &bus_uid_name, const std::string &city) {
    PoiCitySearchOption option;
    option.keyword = bus_uid_name;
    option.city = city;
    option.pageIndex = 0;
    option.pageSize = 4;
    option.isCityLimit = true;

    int cb_return = 1;
    Gate gate;
    SearchApi::GetInstance().PoiCitySearch(
        option,
        [&cb_return, &gate, &city](void *, PoiSearchResult *result,
                             SEARCH_ERROR_CODE errorCode, const std::string &json) {
            const int ec = static_cast<int>(errorCode);
            LOG_FMT("error_code=%d", ec);
            LOG_FMT("ncaa result->curPageIndex = %d", result->curPageIndex);
            PrintPrettyJson(json);
            size_t count = 0;
            if (ec == 0) {
                for (size_t i = 0; i < result->poiInfoList.size(); i++) {
                    if (is_transit_name_valid(result->poiInfoList[i].name)) {
                        LOG_FMT("ncaa【识别结果】: 公交/地铁路线");
                        if (test_BuslineSearch(result->poiInfoList[i].uid, city) == 0) {
                            count ++;
                        }
                    }
                }
                if (count >= 2) {
                    cb_return = 0;
                } else {
                    cb_return = 1;
                }
            } else {
                cb_return = 1;
            }
            gate.notify();
        });

    if (!gate.wait()) {
        LOG_FMT("timeout");
        return 1;
    }
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  DistrictSearch：行政区划搜索
// ─────────────────────────────────────────────────────────────
static int test_DistrictSearch() {
    DistrictSearchOption option;
    option.city = "南京市";
    option.district = "秦淮区";

    Gate gate;
    int errorCode = -1;
    std::string resultJson;

    SearchApi::GetInstance().DistrictSearch(
        option,
        [&](void*, DistrictSearchResult*, SEARCH_ERROR_CODE code, const std::string& json) {
            errorCode = static_cast<int>(code);
            resultJson = json;
            LOG_FMT("error_code=%d", errorCode);
            LOG_FMT("json_len=%zu", json.size());
            PrintPrettyJson(json);
            gate.notify();
        });

    if (!gate.wait(10)) {
        LOG_FMT("FAIL: callback timeout");
        return 1;
    }

    if (errorCode != 0) {
        LOG_FMT("FAIL: error_code=%d", errorCode);
        return 1;
    }

    LOG_FMT("PASS");
    return 0;
}

// ─────────────────────────────────────────────────────────────
//  SuggestionSearch：建议搜索
// ─────────────────────────────────────────────────────────────
static int test_SuggestionSearch() {
    SuggestionSearchOption option;
    option.keyword = "871路";
    option.cityname = "北京";

    Gate gate;
    int errorCode = -1;
    std::string resultJson;

    SearchApi::GetInstance().SuggestionSearch(
        option,
        [&](void*, SuggestionSearchResult*, SEARCH_ERROR_CODE code, const std::string& json) {
            errorCode = static_cast<int>(code);
            resultJson = json;
            LOG_FMT("error_code=%d", errorCode);
            LOG_FMT("json_len=%zu", json.size());
            PrintPrettyJson(json);  
            gate.notify();
        });

    if (!gate.wait(10)) {
        LOG_FMT("FAIL: callback timeout");
        return 1;
    }

    if (errorCode != 0) {
        LOG_FMT("FAIL: error_code=%d", errorCode);
        return 1;
    }

    LOG_FMT("PASS");
    return 0;
}

// ─────────────────────────────────────────────────────────────
//  WeatherSearch：天气搜索
// ─────────────────────────────────────────────────────────────
static int test_WeatherSearch() {
    WeatherSearchOption option;
    // option.districtID = "110100";  // 北京市
    option.location = Coordinate(31.974292, 118.665916); 

    Gate gate;
    int errorCode = -1;
    std::string resultJson;

    SearchApi::GetInstance().WeatherSearch(
        option,
        [&](void*, WeatherSearchResult*, SEARCH_ERROR_CODE code, const std::string& json) {
            errorCode = static_cast<int>(code);
            resultJson = json;
            LOG_FMT("error_code=%d", errorCode);
            LOG_FMT("json_len=%zu", json.size());
            PrintPrettyJson(json);
            gate.notify();
        });

    if (!gate.wait(10)) {
        LOG_FMT("FAIL: callback timeout");
        return 1;
    }

    if (errorCode != 0) {
        LOG_FMT("FAIL: error_code=%d", errorCode);
        return 1;
    }

    LOG_FMT("PASS");
    return 0;
}

#endif // SEARCH_API_TEST_H
