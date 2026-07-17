//
//  district_search_option.h
//  Search
//
//  Created by zhangbaojin on 2023/10/18.
//

#ifndef DISTRICT_SEARCH_OPTION_H
#define DISTRICT_SEARCH_OPTION_H

#include <string>
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class DistrictSearchOption
 * @brief 行政区域检索信息
 */
class DistrictSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    DistrictSearchOption();
    /**
     * @brief 析构函数
     */
    ~DistrictSearchOption();
    /**
     * @brief 城市名字（必须）
     */
    std::string city;
    /**
     * @brief 区县名字（可选）
     */
    std::string district;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* DISTRICT_SEARCH_OPTION_H */
