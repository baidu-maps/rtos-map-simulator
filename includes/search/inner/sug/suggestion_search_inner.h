//
//  suggestion_search_inner.h
//  Search
//
//  Created by zhangbaojin on 2023/10/19.
//

#ifndef SUGGESTION_SEARCH_INNER_H
#define SUGGESTION_SEARCH_INNER_H

#include <functional>
#include "suggestion_search_option.h"
#include "suggestion_search_result.h"

#include "search_inner_namespace.h"
#include "search_define.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN

/**
 * @brief 定义sug检索回调函数类型
 */
using SuggestionSearchResultCallbackInner = std::function<void(
    void *search,
    SuggestionSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class SuggestionSearchImpl
 * @brief sug检索类实现
 */
class SuggestionSearchImpl
{
public:
    void sendSuggestionSearch(SuggestionSearchOption option, SuggestionSearchResultCallbackInner resultBlock);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* SUGGESTION_SEARCH_INNER_H */
