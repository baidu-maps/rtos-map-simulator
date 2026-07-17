//
//  route_line.h
//  Search
//
//  Created by zhangbaojin on 2023/10/25.
//

#ifndef ROUTE_LINE_H
#define ROUTE_LINE_H

#include <memory>

#include "route_node.h"
#include "route_step.h"
#include "route_search_type.h"
#include "../search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class RouteLine
 * @brief 此类表示路线数据结构的基类,表示一条路线，路线可能包括：路线规划中的换乘/驾车/步行路线
 * 此类为路线数据结构的基类，一般关注其子类对象即可，无需直接生成该类对象
 */
class RouteLine
{
public:
    /**
     * @brief 构造函数
     */
    RouteLine();
    /**
     * @brief 析构函数
     */
    ~RouteLine();
    /**
     * @brief 路线长度 单位： 米
     */
    int distance;

    /**
     * @brief 路线耗时
     */
    Time duration;

    /**
     * @brief 路线起点信息
     */
    std::shared_ptr<RouteNode> starting;

    /**
     * @brief 路线终点信息
     */
    std::shared_ptr<RouteNode> terminal;

    /**
     * @brief 路线名称(预留字段，现为空)
     */
    std::string title;
};

/**
 * @class WalkingRouteLine
 * @brief 此类表示一条步行路线
 */
class WalkingRouteLine : public RouteLine
{
public:
    /**
     * @brief 构造函数
     */
    WalkingRouteLine();
    /**
     * @brief 析构函数
     */
    ~WalkingRouteLine();
    /**
     * @brief 路线中的所有路段
     */
    std::vector<std::shared_ptr<WalkingStep>> steps;
};

/**
 * @class RidingRouteLine
 * @brief 此类表示一条骑行路线
 */
class RidingRouteLine : public RouteLine
{
public:
    /**
     * @brief 构造函数
     */
    RidingRouteLine();
    /**
     * @brief 析构函数
     */
    ~RidingRouteLine();
    /**
     * @brief 路线中的所有路段
     */
    std::vector<std::shared_ptr<RidingStep>> steps;
};

/**
 * @class TransitRouteLine
 * @brief 此类表示一个换乘路线，换乘路线将根据既定策略调配多种交通工具
 */
class TransitRouteLine : public RouteLine
{
public:
    /**
     * @brief 构造函数
     */
    TransitRouteLine();
    /**
     * @brief 析构函数
     */
    ~TransitRouteLine();
    /**
     * @brief 路线中的所有路段
     */
    std::vector<std::shared_ptr<TransitStep>> steps;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* ROUTE_LINE_H */
