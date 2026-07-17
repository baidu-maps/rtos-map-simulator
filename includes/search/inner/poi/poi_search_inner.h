// poi_search_inner.h
// Search
//
// Created by zhangbaojin on 2023/8/22.
//

#ifndef POI_SEARCH_INNER_H
#define POI_SEARCH_INNER_H

#include <functional>
#include "poi_search_option.h"
#include "poi_search_result.h"

#include "search_inner_namespace.h"
#include "search_define.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
/**
 * @brief 定义poi检索回调函数类型
 */
using PoiResultCallbackInner = std::function<void(
    void *search,
    PoiSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 定义poi祥情检索的回调函数类型
 */
using PoiDetailResultCallbackInner = std::function<void(
    void *search,
    PoiDetailSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class PoiCitySearchImpl
 * @brief POI城市检索请求类实现
 */
class PoiCitySearchImpl
{
public:
    void sendPOICitySearch(PoiCitySearchOption option, PoiResultCallbackInner resultBlock);
};

/**
 * @class PoiNearbySearchImpl
 * @brief POI周边检索请求类实现
 */
class PoiNearbySearchImpl
{
public:
    void sendPOINearbySearch(PoiNearbySearchOption option, PoiResultCallbackInner resultBlock);
};

/**
 * @class PoiBoundSearchImpl
 * @brief POI矩形区域检索请求类实现
 */
class PoiBoundSearchImpl
{
public:
    void sendPOIBoundsSearch(PoiBoundSearchOption option, PoiResultCallbackInner resultBlock);
};

/**
 * @class PoiDetailSearchImpl
 * @brief POI详情检索请求类实现
 */
class PoiDetailSearchImpl
{
public:
    void sendPOIDetailSearch(PoiDetailSearchOption option, PoiDetailResultCallbackInner resultBlock);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* POI_SEARCH_INNER_H */
