//
//  route_search_result.h
//  Search
//
//  Created by zhangbaojin on 2023/10/25.
//

#ifndef ROUTE_SEARCH_RESULT_H
#define ROUTE_SEARCH_RESULT_H

#include <memory>

#include "common/route_line.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class WalkingSearchResult
 * @brief 步行路线规划结果类
 */
class WalkingSearchResult
{
public:
    /**
     * @brief 构造函数
     */
    WalkingSearchResult();
    /**
     * @brief 析构函数
     */
    ~WalkingSearchResult();

    /**
     * @brief 返回起点或终点的地址信息结果
     */
    std::shared_ptr<SuggestAddrInfo> suggestAddrResult;

    /**
     * @brief 步行结果,现在只返回一条。成员类型为WalkingRouteLine
     */
    std::vector<std::shared_ptr<WalkingRouteLine>> routes;
};

/**
 * @class RidingSearchResult
 * @brief 骑行路线规划结果类
 */
class RidingSearchResult
{
public:
    /**
     * @brief 构造函数
     */
    RidingSearchResult();
    /**
     * @brief 析构函数
     */
    ~RidingSearchResult();
    /**
     * @brief 返回起点或终点的地址信息结果
     */
    std::shared_ptr<SuggestAddrInfo> suggestAddrResult;

    /**
     * @brief 骑行路线结果,成员类型为RidingRouteLine
     */
    std::vector<std::shared_ptr<RidingRouteLine>> routes;
};

/**
 * @class MotorcycleSearchResult
 * @brief 摩托车路线规划结果类
 */
class MotorcycleSearchResult
{
public:
    /**
     * @brief 构造函数
     */
    MotorcycleSearchResult();
    /**
     * @brief 析构函数
     */
    ~MotorcycleSearchResult();
    /**
     * @brief 返回起点或终点的地址信息结果
     */
    std::shared_ptr<SuggestAddrInfo> suggestAddrResult;

    /**
     * @brief 限行结果提示信息，无限行路线时为空
     */
    std::string restriction;

    /**
     * @brief 摩托车路线结果,成员类型为MotorcycleRouteLine
     */
    std::vector<std::shared_ptr<MotorcycleRouteLine>> routes;
};

/**
 * @class TransitSearchResult
 * @brief 公交路线规划结果类
 */
class TransitSearchResult
{
public:
    /**
     * @brief 构造函数
     */
    TransitSearchResult();
    /**
     * @brief 析构函数
     */
    ~TransitSearchResult();
    /**
     * @brief 该路线打车信息
     */
    std::shared_ptr<TaxiInfo> taxiInfo;

    /**
     * @brief 返回起点或终点的地址信息结果
     */
    std::shared_ptr<SuggestAddrInfo> suggestAddrResult;

    /**
     * @brief 方案数组,成员类型为TransitRouteLine
     */
    std::vector<std::shared_ptr<TransitRouteLine>> routes;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* ROUTE_SEARCH_RESULT_H */
