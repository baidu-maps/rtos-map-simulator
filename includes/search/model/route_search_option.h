//
//  route_search_option.h
//  Search
//
//  Created by zhangbaojin on 2023/10/25.
//

#ifndef ROUTE_SEARCH_OPTION_H
#define ROUTE_SEARCH_OPTION_H

#include <string>
#include <vector>
#include <memory>

#include "common/plan_node.h"
#include "common/route_search_type.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN

/**
 * @class RouteSearchOption
 * @brief 路线查询基础信息类
 */
class RouteSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    RouteSearchOption();
    /**
     * @brief 析构函数
     */
    ~RouteSearchOption();
    /**
     * @brief 检索的起点，可通过关键字、坐标两种方式指定。cityID可参考官方网站-开发文档-开发资源
     * 优先级：pt > cityID+name > cityName+name
     */
    PlanNode from;

    /**
     * @brief 检索的起点，可通过关键字、坐标两种方式指定。cityID可参考官方网站-开发文档-开发资源
     * 优先级：pt > cityID+name > cityName+name
     */
    PlanNode to;

    /**
     * @brief 期望返回的路线条数（步骑行/公交 simplify 生效），默认 1，最大 3
     */
    int resultNum = 1;
};

/**
 * @class RouteSearchOption
 * @brief 步行查询基础信息类
 */
class WalkingSearchOption : public RouteSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    WalkingSearchOption();
    /**
     * @brief 析构函数
     */
    ~WalkingSearchOption();
};

/**
 * @class RidingSearchOption
 * @brief 骑行查询基础信息类
 */
class RidingSearchOption : public RouteSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    RidingSearchOption();
    /**
     * @brief 析构函数
     */
    ~RidingSearchOption();
    /**
     * @brief 骑行类型（0：普通骑行，1：电动车骑行），默认是普通骑行
     */
    int ridingType = 0;

    /**
     * @brief 骑行途经点（目前只支持一个途径点）
     */
    std::vector<PlanNode> wayPointsArray;
};

/**
 * @class TransitSearchOption
 * @brief 公交查询基础信息类
 */
class TransitSearchOption : public RouteSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    TransitSearchOption();
    /**
     * @brief 析构函数
     */
    ~TransitSearchOption();
    /**
     * @brief 城市名，用于在哪个城市内进行检索
     */
    std::string city;

    /**
     * @brief 公交检索策略，默认使用TransitPolicy::TIME_FIRST
     */
    TransitPolicy transitPolicy = TransitPolicy::TIME_FIRST;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* ROUTE_SEARCH_OPTION_H */
