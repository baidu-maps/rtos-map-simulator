//
//  suggestion_search_option.h
//  Search
//
//  Created by zhangbaojin on 2023/10/19.
//

#ifndef SUGGESTION_SEARCH_OPTION_H
#define SUGGESTION_SEARCH_OPTION_H

#include <string>
#include "common/coordinate.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class SuggestionSearchOption
 * @brief sug检索信息类
 */
class SuggestionSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    SuggestionSearchOption();
    /**
     * @brief 析构函数
     */
    ~SuggestionSearchOption();
    /**
     * @brief 检索关键字，必选
     */
    std::string keyword;
    /**
     * @brief 城市名，参数也可以传入citycode，必选
     */
    std::string cityname;
    /**
     * @brief 指定位置，可选
     */
    Coordinate location;
    /**
     * @brief 是否只返回指定城市检索结果（默认：NO）
     */
    bool cityLimit;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* SUGGESTION_SEARCH_OPTION_H */
