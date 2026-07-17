//
//  route_step.h
//  Search
//
//  Created by zhangbaojin on 2023/10/20.
//

#ifndef ROUTE_STEP_H
#define ROUTE_STEP_H

#include <string>
#include <vector>
#include <memory>

#include "coordinate.h"
#include "route_node.h"
#include "route_search_type.h"
#include "../search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class RouteStep
 * @brief 此类表示路线中的一个路段（基类）
 */
class RouteStep
{
public:
    RouteStep();
    ~RouteStep();

    /**
     * @brief 路段长度 单位： 米
     */
    int distance;

    /**
     * @brief 路段耗时 单位： 秒
     */
    int duration;

    /**
     * @brief 路段所经过的地理坐标集合
     */
    std::vector<Coordinate> points;

    /**
     * @brief 路段所经过的地理坐标集合内点的个数
     */
    int pointsCount;
};

/**
 * @class BusStep
 * @brief 此类表示公交线路中的一个路段
 */
class BusStep : public RouteStep
{
public:
    /**
     * @brief 构造函数
     */
    BusStep();

    /**
     * @brief 析构函数
     */
    ~BusStep();
};

/**
 * @class WalkingStep
 * @brief 此类表示步行路线中的一个路段
 */
class WalkingStep : public RouteStep
{
public:
    /**
     * @brief 构造函数
     */
    WalkingStep();

    /**
     * @brief 析构函数
     */
    ~WalkingStep();

    /**
     * @brief 该路段起点方向值
     */
    int direction;

    /**
     * @brief 路段入口信息
     */
    std::shared_ptr<RouteNode> entrace;

    /**
     * @brief 获取该路段入口指示信息
     */
    std::string entraceInstruction;

    /**
     * @brief 路段出口信息
     */
    std::shared_ptr<RouteNode> exit;

    /**
     * @brief 获取该路段出口指示信息
     */
    std::string exitInstruction;

    /**
     * @brief 获取该路段指示信息
     */
    std::string instruction;
};

/**
 * @brief 此类表示骑行路线中的一个路段
 */
class RidingStep : public RouteStep
{
public:
    /**
     * @brief 构造函数
     */
    RidingStep();

    /**
     * @brief 析构函数
     */
    ~RidingStep();

    /**
     * @brief 该路段起点方向值
     */
    int direction;

    /**
     * @brief 路段入口信息
     */
    std::shared_ptr<RouteNode> entrace;

    /**
     * @brief 获取该路段入口指示信息
     */
    std::string entraceInstruction;

    /**
     * @brief 路段出口信息
     */
    std::shared_ptr<RouteNode> exit;

    /**
     * @brief 获取该路段出口指示信息
     */
    std::string exitInstruction;

    /**
     * @brief 获取该路段指示信息
     */
    std::string instruction;

    /**
     * @brief 路段名
     */
    std::string name;

    /**
     * @brief 转弯类型
     */
    std::string turnType;
};

/**
 * @class TransitStep
 * @brief 此类表示公交换乘路线中的一个路段
 */
class TransitStep : public RouteStep
{
public:
    /**
     * @brief 构造函数
     */
    TransitStep();

    /**
     * @brief 析构函数
     */
    ~TransitStep();

    /**
     * @brief 路段入口信息
     */
    std::shared_ptr<RouteNode> entrace;

    /**
     * @brief 路段出口信息
     */
    std::shared_ptr<RouteNode> exit;

    /**
     * @brief 路段换乘说明
     */
    std::string instruction;

    /**
     * @brief 路段类型
     */
    TransitStepType stepType;

    /**
     * @brief 当路段为公交路段或地铁路段时，可以获取交通工具信息
     */
    std::shared_ptr<VehicleInfo> vehicleInfo;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* ROUTE_STEP_H */
