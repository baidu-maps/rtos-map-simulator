//
//  district_search_result.h
//  Search
//
//  Created by zhangbaojin on 2023/10/18.
//

#ifndef DISTRICT_SEARCH_RESULT_H
#define DISTRICT_SEARCH_RESULT_H

#include <string>
#include <vector>

#include "common/coordinate.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class DistrictSearchResult
 * @brief 行政区域检索结果
 */
class DistrictSearchResult
{
public:
    /**
     * @brief 构造函数
     */
    DistrictSearchResult();
    /**
     * @brief 析构函数
     */
    ~DistrictSearchResult();
    /**
     * @brief 行政区域编码
     */
    int code;
    /**
     * @brief 行政区域名称
     */
    std::string name;
    /**
     * @brief 行政区域中心点
     */
    Coordinate center;
    /**
     * @brief 行政区边界直角地理坐标点数据(string数组，字符串数据格式为: ("x,y;x,y")
     */
    std::vector<std::string> paths;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* DISTRICT_SEARCH_RESULT_H */
