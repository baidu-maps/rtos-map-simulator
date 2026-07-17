//
//  busline_search_result.h
//  Search
//
//  Created by zhangbaojin on 2023/10/20.
//

#ifndef BUSLINE_SEARCH_RESULT_H
#define BUSLINE_SEARCH_RESULT_H

#include <string>
#include <vector>

#include "common/route_node.h"
#include "common/route_step.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class BuslineSearchResult
 * @brief 公共交通路线查询结果类
 */
class BuslineSearchResult
{
public:
    BuslineSearchResult();
    ~BuslineSearchResult();

    /**
     * @brief 公交线路名称
     */
    std::string busLineName;

    /**
     * @brief 公交线路方向
     */
    std::string busLineDirection;

    /**
     * @brief 公交线路uid
     */
    std::string uid;

    /**
     * @brief 公交路线首班车时间
     */
    std::string startTime;

    /**
     * @brief 公交路线末班车时间
     */
    std::string endTime;

    /**
     * @brief 公交路线是否有月票
     */
    int isMonTicket;

    /**
     * @brief 起步票价
     */
    float basicPrice;

    /**
     * @brief 全程票价
     */
    float totalPrice;

    /**
     * @brief 所有公交站点信息,成员类型为BusStation
     */
    std::vector<BusStation> busStations;

    /**
     * @brief 公交路线分段信息，成员类型为BusStep
     */
    std::vector<BusStep> busSteps;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* BUSLINE_SEARCH_RESULT_H */
