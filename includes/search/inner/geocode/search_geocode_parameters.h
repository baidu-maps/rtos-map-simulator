//
//  search_geocode_parameters.h
//  Search
//
//  Created by zhangbaojin on 2023/10/18.
//

#ifndef SEARCH_GEOCODE_PARAMETERS_H
#define SEARCH_GEOCODE_PARAMETERS_H

#include <string>
#include <map>
#include <vector>

#include "search_inner_namespace.h"
#include "search_define.h"
#include "model/geocode_search_option.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
class SearchGeocodeParameters
{
public:
    /**
     * @brief 地理编码检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getGeocodeParameters(GeoCodeSearchOption option);
    /**
     * @brief 反地理编码检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getReverseGeoCodeParameters(ReverseGeoCodeSearchOption option);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* SEARCH_GEOCODE_PARAMETERS_H */
