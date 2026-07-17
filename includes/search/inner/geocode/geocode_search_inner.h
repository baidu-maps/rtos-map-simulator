//
//  geocode_search_inner.h
//  Search
//
//  Created by zhangbaojin on 2023/10/18.
//

#ifndef GEOCODE_SEARCH_INNER_H
#define GEOCODE_SEARCH_INNER_H

#include <functional>
#include "geocode_search_option.h"
#include "geocode_search_result.h"

#include "search_inner_namespace.h"
#include "search_define.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
/**
 * @brief 定义地理编码检索回调函数类型
 */
using GeocodeResultCallbackInner = std::function<void(
    void *search,
    GeoCodeSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 定义逆地理编码检索回调函数类型
 */
using ReverseGeocodeResultCallbackInner = std::function<void(
    void *search,
    ReverseGeoCodeSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class GeoCodeSearchImpl
 * @brief 地理编码检索类实现
 */
class GeoCodeSearchImpl
{
public:
    void sendGeoCodeSearch(GeoCodeSearchOption option, GeocodeResultCallbackInner resultBlock);
};

/**
 * @class ReverseGeoCodeSearchImpl
 * @brief 逆地理编码检索类实现
 */
class ReverseGeoCodeSearchImpl
{
public:
    void sendReverseGeoCodeSearch(ReverseGeoCodeSearchOption option, ReverseGeocodeResultCallbackInner resultBlock);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* GEOCODE_SEARCH_INNER_H */
