#ifndef OFFLINE_API_TEST_H
#define OFFLINE_API_TEST_H

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "offline/map_offline_api.h"
#include "offline/map_offline_types.h"
#include "offline/map_offline_parser.h"
#include "test_common.h"

using namespace baidu::rtos_map;
using namespace baidu::rtos_map::utils;
using namespace baidu::rtos_map::offline;

// ─────────────────────────────────────────────────────────────
//  RequestVersion：拉取离线包版本号 + 可下载城市列表
// ─────────────────────────────────────────────────────────────
static int test_RequestVersion() {
    auto *offline = baidu::rtos_map::offline::MapOfflineApi::GetInstance();

    int cb_return = 1;
    Gate gate;

    int ret = offline->RequestVersion(
        [&cb_return, &gate, offline](const baidu::rtos_map::offline::MapOfflineGetVersionCode& errCode) {
            const int ec = static_cast<int>(errCode);
            switch (errCode) {
                case baidu::rtos_map::offline::MapOfflineGetVersionCode::Ok:
                    LOG_FMT("errCode=%d (Ok)", ec);
                    cb_return = 0;
                    break;
                case baidu::rtos_map::offline::MapOfflineGetVersionCode::TokenEmpty:
                    LOG_FMT("errCode=%d (TokenEmpty)", ec);
                    cb_return = 1;
                    break;
                case baidu::rtos_map::offline::MapOfflineGetVersionCode::RequestErr:
                    LOG_FMT("errCode=%d (RequestErr)", ec);
                    cb_return = 1;
                    break;
                case baidu::rtos_map::offline::MapOfflineGetVersionCode::HttpFailed:
                    LOG_FMT("errCode=%d (HttpFailed)", ec);
                    cb_return = 1;
                    break;
                case baidu::rtos_map::offline::MapOfflineGetVersionCode::WriteFailed:
                    LOG_FMT("errCode=%d (WriteFailed)", ec);
                    cb_return = 1;
                    break;
                default:
                    LOG_FMT("errCode=%d (Unknown)", ec);
                    cb_return = 1;
                    break;
            }

            if (errCode == baidu::rtos_map::offline::MapOfflineGetVersionCode::Ok) {
                std::vector<baidu::rtos_map::offline::OfflineCityInfo> cities;
                offline->GetDownloadableCityList(cities);
                LOG_FMT("downloadable city count=%zu", cities.size());

                cJSON* resultArray = cJSON_CreateArray();
                if (resultArray) {
                    for (const auto& city : cities) {
                        cJSON* cityJson = CityInfo2JSON(city);
                        cJSON_AddItemToArray(resultArray, cityJson);
                    }
                    char* jsonArray = cJSON_PrintUnformatted(resultArray);
                    LOG_FMT("jsonArray addr: %p", jsonArray);
                    if (jsonArray) {
                        LOG_FMT("jsonArray: %s", jsonArray);
                        V_cjson_free(jsonArray);
                    } else {
                        LOG_FMT("jsonArray is null");
                    }
                    cJSON_Delete(resultArray);
                } else {
                    LOG_FMT("array is null");
                }
            }
            gate.notify();
        });

    LOG_FMT("RequestVersion() returned %d", ret);

    if (!gate.wait(15)) {
        LOG_FMT("timeout");
        return 1;
    }
    LOG_FMT("%s", cb_return == 0 ? "ok" : "failed");
    return cb_return;
}

// ─────────────────────────────────────────────────────────────
//  OfflineGetDownloadedCityList：查询本地已下载城市列表
// ─────────────────────────────────────────────────────────────
static int test_OfflineGetDownloadedCityList() {
    auto *offline = MapOfflineApi::GetInstance();
    std::vector<OfflineCityInfo> cities;
    offline->GetDownloadedCityList(cities);
    LOG_FMT("count=%zu", cities.size());

    cJSON* arr = cJSON_CreateArray();
    for (const auto& city : cities) {
        cJSON* cityJson = CityInfo2JSON(city);
        char* cityJsonStr = cJSON_PrintUnformatted(cityJson);
        V_cjson_free(cityJsonStr);
        cJSON *combinedObj = cJSON_CreateObject();
        cJSON_AddItemToObject(combinedObj, city.name.c_str(), cityJson);
        cJSON_AddItemToArray(arr, combinedObj);
    }
    char* jsonArray = cJSON_PrintUnformatted(arr);
    LOG_FMT("json=\n%s", jsonArray ? jsonArray : "null");
    V_cjson_free(jsonArray);
    cJSON_Delete(arr);
    return 0;
}

// ─────────────────────────────────────────────────────────────
//  OfflineGetOfflineCityInfo：按城市名批量查询离线信息
// ─────────────────────────────────────────────────────────────
static int test_OfflineGetOfflineCityInfo(const std::vector<std::string>& cityNames) {
    auto *offline = MapOfflineApi::GetInstance();
    std::vector<OfflineCityInfo> cities;
    offline->GetOfflineCityInfo(cityNames, cities);
    LOG_FMT("query=%zu hit=%zu", cityNames.size(), cities.size());

    cJSON* resultArray = cJSON_CreateArray();
    if (resultArray) {
        for (const auto& city : cities) {
            cJSON* cityJson = CityInfo2JSON(city);
            cJSON *combinedObj = cJSON_CreateObject();
            cJSON_AddItemToObject(combinedObj, city.name.c_str(), cityJson);
            cJSON_AddItemToArray(resultArray, combinedObj);
        }
        char* jsonArray = cJSON_PrintUnformatted(resultArray);
        std::fprintf(stderr, "[%s] jsonArray:  %s", __func__, jsonArray);
        std::fprintf(stderr, "[%s] jsonArray length: %zu", __func__, jsonArray ? std::strlen(jsonArray) : 0);
        if (jsonArray) {
            V_cjson_free(jsonArray);
        } else {
            LOG_FMT("jsonArray is null");
        }
        cJSON_Delete(resultArray);
    }
    return cities.size() == cityNames.size() ? 0 : 1;
}

#endif // OFFLINE_API_TEST_H
