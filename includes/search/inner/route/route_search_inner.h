//
//  route_search_inner.h
//  Search
//
//  Created by zhangbaojin on 2023/10/25.
//

#ifndef ROUTE_SEARCH_INNER_H
#define ROUTE_SEARCH_INNER_H

#include <functional>
#include "model/route_search_option.h"
#include "model/route_search_result.h"

#include "search_inner_namespace.h"
#include "search_define.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
/**
 * @brief 定义步行检索回调函数类型
 */
using WalkingSearchResultCallbackInner = std::function<void(
    void *search,
    WalkingSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class WalkingSearchImpl
 * @brief 步行检索类实现
 */
class WalkingSearchImpl
{
public:
    void sendWalkingSearch(WalkingSearchOption option, WalkingSearchResultCallbackInner resultBlock);
    void sendSimpleWalkingSearch(WalkingSearchOption option, WalkingSearchResultCallbackInner resultBlock);
    static std::string handleWalkingResponse(const char *respBody);
};

/**
 * @brief 定义骑行检索回调函数类型
 */
using RidingSearchResultCallbackInner = std::function<void(
    void *search,
    RidingSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class RidingSearchImpl
 * @brief 骑行检索类实现
 */
class RidingSearchImpl
{
public:
    void sendRidingSearch(RidingSearchOption option, RidingSearchResultCallbackInner resultBlock);
    void sendSimpleRidingSearch(RidingSearchOption option, RidingSearchResultCallbackInner resultBlock);
    static std::string handleRidingResponse(const char *respBody);
};

/**
 * @brief 定义市内公交检索回调函数类型
 */
using TransitSearchResultCallbackInner = std::function<void(
    void *search,
    TransitSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class TransitSearchImpl
 * @brief 市内公交检索类实现
 */
class TransitSearchImpl
{
public:
    void sendTransitSearch(TransitSearchOption option, TransitSearchResultCallbackInner resultBlock);
    void sendSimpleTransitSearch(TransitSearchOption option, TransitSearchResultCallbackInner resultBlock);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* ROUTE_SEARCH_INNER_H */
