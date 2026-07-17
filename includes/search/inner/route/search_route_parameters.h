//
//  search_route_parameters.h
//  Search
//
//  Created by zhangbaojin on 2023/10/25.
//

#ifndef SEARCH_ROUTE_PARAMETERS_H
#define SEARCH_ROUTE_PARAMETERS_H

#include <string>
#include <map>
#include <vector>

#include "search_inner_namespace.h"
#include "search_define.h"
#include "model/route_search_option.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_INNER_BEGIN
class SearchRouteParameters
{
public:
    /**
     * @brief 步行检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getWalkingParameters(WalkingSearchOption option);

    /**
     * @brief 骑行检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getRidingParameters(RidingSearchOption option);

    /**
     * @brief 市内公交检索的请求参数拼接
     *
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getTransitParameters(TransitSearchOption option);

    /**
     * @brief 公共交通路线查询检索的请求参数拼接
     * @details（支持市内和跨城）(注：起终点城市不支持cityId),由于市内公交检索服务为迁移，暂用跨城公交接口 Since 20234-02-21
     * @param option 检索信息参数
     * @return std::map<std::string, std::string> 参数键值对
     */
    static std::map<std::string, std::string> getMassTransitParameters(TransitSearchOption option);
};
NAMESPACE_BAIDU_SEARCH_INNER_END
#endif /* SEARCH_ROUTE_PARAMETERS_H */
