//
//  search_poi_parameters.h
//  Search
//
//  Created by zhangbaojin on 2023/8/22.
//

#ifndef SEARCH_POI_PARAMETERS_H
#define SEARCH_POI_PARAMETERS_H

#include <string>
#include <map>
#include <vector>

#include "search_inner_namespace.h"
#include "search_define.h"
#include "model/poi_search_option.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
class SearchPOIParameters
{
public:
    /**
     * @brief POI城市检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getPOICityParameters(PoiCitySearchOption option);

    /**
     * @brief POI周边检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getPOINearbyParameters(PoiNearbySearchOption option);

    /**
     * @brief POI矩形区域检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getPOIBoundsParameters(PoiBoundSearchOption option);

    /**
     * @brief POI详情检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getPOIDetailParameters(PoiDetailSearchOption option);

private:
    /**
     * @brief 拼接过滤条件所需要的参数
     *
     * @param filter POI过滤条件类
     * @return std::string 返回拼接好的过滤条件参数
     */
    static std::string appendFilterParameters(PoiSearchFilter filter);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* SEARCH_POI_PARAMETERS_H */
