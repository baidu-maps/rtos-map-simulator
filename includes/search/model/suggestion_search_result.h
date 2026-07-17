//
//  suggestion_search_result.h
//  Search
//
//  Created by zhangbaojin on 2023/10/19.
//

#ifndef SUGGESTION_SEARCH_RESULT_H
#define SUGGESTION_SEARCH_RESULT_H

#include <string>
#include <vector>

#include "common/coordinate.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class SuggestionChildrenInfo
 * @brief Sug检索子节点结果类
 */
class SuggestionChildrenInfo
{
public:
    /**
     * @brief 构造函数
     */
    SuggestionChildrenInfo();
    /**
     * @brief 析构函数
     */
    ~SuggestionChildrenInfo();
    /**
     * @brief poi子点uid
     */
    std::string uid;
    /**
     * @brief poi子点名称
     */
    std::string name;
    /**
     * @brief poi子点简称
     */
    std::string showName;
};

/**
 * @class SuggestionInfo
 * @brief Sug检索结果信息类
 */
class SuggestionInfo
{
public:
    /**
     * @brief 构造函数
     */
    SuggestionInfo();
    /**
     * @brief 析构函数
     */
    ~SuggestionInfo();
    /**
     * @brief 联想词联想词名称
     */
    std::string key;
    /**
     * @brief 联想结果经纬度坐标
     */
    Coordinate location;
    /**
     * @brief 联想结果唯一标示，ID
     */
    std::string uid;
    /**
     * @brief 联想结果所在城市
     */
    std::string city;
    /**
     * @brief 联想结果所在区县
     */
    std::string district;
    /**
     * @brief 联想结果分类
     */
    std::string tag;
    /**
     * @brief 联想结果地址
     */
    std::string address;
    /**
     * @brief 联想结果子节点
     */
    std::vector<SuggestionChildrenInfo> children;
};

/**
 * @class SuggestionSearchResult
 * @brief Sug检索结果类
 */
class SuggestionSearchResult
{
public:
    /**
     * @brief 构造函数
     */
    SuggestionSearchResult();
    /**
     * @brief 析构函数
     */
    ~SuggestionSearchResult();
    /**
     * @brief Sug检索结果列表
     */
    std::vector<SuggestionInfo> suggestionList;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* SUGGESTION_SEARCH_RESULT_H */
