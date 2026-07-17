#ifndef MAP_OFFLINE_PARSER_H
#define MAP_OFFLINE_PARSER_H

#include "cJSON.h"
#include "map_offline_types.h"

namespace baidu::rtos_map::offline {
    using namespace baidu::rtos_map::utils;
    
    cJSON* CityInfo2JSON(const OfflineCityInfo& cityInfo) {
        cJSON* cityObj = cJSON_CreateObject();
        if (!cityObj) {
            // CVLOG_DEBUG("cityObj is null");
            return nullptr;
        }
        cJSON_AddNumberToObject(cityObj, "id", cityInfo.id);
        cJSON_AddNumberToObject(cityObj, "size", cityInfo.size);
        cJSON_AddNumberToObject(cityObj, "downedSize", cityInfo.downedSize);
        cJSON_AddStringToObject(cityObj, "name", cityInfo.name.c_str());
        cJSON_AddStringToObject(cityObj, "pinyin", cityInfo.pinyin.c_str());
        cJSON_AddStringToObject(cityObj, "province", cityInfo.province.c_str());
        cJSON_AddStringToObject(cityObj, "ver", cityInfo.ver.c_str());
        cJSON_AddNumberToObject(cityObj, "status", static_cast<int>(cityInfo.status));

        return cityObj;
    }
}

#endif