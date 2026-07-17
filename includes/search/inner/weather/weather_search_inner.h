//
//  weather_search_inner.h
//  Search
//
//  Created by zhangbaojin on 2023/10/19.
//

#ifndef WEATHER_SEARCH_INNER_H
#define WEATHER_SEARCH_INNER_H

#include <functional>
#include "weather_search_option.h"
#include "weather_search_result.h"

#include "search_inner_namespace.h"
#include "search_define.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
/**
 * @brief 定义天气检索回调函数类型
 */
using WeatherSearchResultCallbackInner = std::function<void(
    void *search,
    WeatherSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class WeatherSearchImpl
 * @brief 天气检索类实现
 */
class WeatherSearchImpl
{
public:
    void sendWeatherSearch(WeatherSearchOption option, WeatherSearchResultCallbackInner resultBlock);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* WEATHER_SEARCH_INNER_H */
