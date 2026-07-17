//
//  busline_search_inner.h
//  Search
//
//  Created by zhangbaojin on 2023/10/20.
//

#ifndef BUSLINE_SEARCH_INNER_H
#define BUSLINE_SEARCH_INNER_H

#include <functional>
#include "busline_search_option.h"
#include "busline_search_result.h"

#include "search_inner_namespace.h"
#include "search_define.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
/**
 * @brief 定义公交详情检索回调函数类型
 */
using BuslineSearchResultCallbackInner = std::function<void(
    void *search,
    BuslineSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class BuslineSearchImpl
 * @brief 公交详情检索类实现
 */
class BuslineSearchImpl
{
public:
    void sendBuslineSearch(BuslineSearchOption option, BuslineSearchResultCallbackInner resultBlock);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* BUSLINE_SEARCH_INNER_H */
