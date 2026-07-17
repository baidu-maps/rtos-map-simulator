//
//  district_search_inner.h
//  Search
//
//  Created by zhangbaojin on 2023/10/18.
//

#ifndef DISTRICT_SEARCH_INNER_H
#define DISTRICT_SEARCH_INNER_H

#include <functional>
#include "district_search_option.h"
#include "district_search_result.h"

#include "search_inner_namespace.h"
#include "search_define.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
/**
 * @brief 定义行政区域检索回调函数类型
 */
using DistrictSearchResultCallbackInner = std::function<void(
    void *search,
    DistrictSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class DistrictSearchImpl
 * @brief 行政区域检索类实现
 */
class DistrictSearchImpl
{
public:
    void sendDistrictSearch(DistrictSearchOption option, DistrictSearchResultCallbackInner resultBlock);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* DISTRICT_SEARCH_INNER_H */
