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
#include "search_namespace.h"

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
 * @brief 此类表示摩托车路段中的一段路况
 */
class MotorcycleTrafficCondition
{
public:
    /**
     * @brief 路况指数（0：无路况，1：畅通，2：缓行，3：拥堵，4：非常拥堵）
     */
    int status = 0;

    /**
     * @brief 从当前坐标点开始，路段坐标中路况相同的坐标点个数
     */
    int geoCnt = 0;

    /**
     * @brief 从当前坐标点开始，路况相同的距离 单位： 米
     */
    double distance = 0.0;
};

/**
 * @brief 此类表示摩托车路线中的一个路段
 */
class MotorcycleStep : public RouteStep
{
public:
    /**
     * @brief 构造函数
     */
    MotorcycleStep();

    /**
     * @brief 析构函数
     */
    ~MotorcycleStep();

    /**
     * @brief 该路段起点方向值（进入道路的角度，与正北方向顺时针夹角，按 30 度分档）
     */
    int direction = 0;

    /**
     * @brief 路段入口信息
     */
    std::shared_ptr<RouteNode> entrace;

    /**
     * @brief 路段出口信息
     */
    std::shared_ptr<RouteNode> exit;

    /**
     * @brief 路段名（道路名称），未命名道路为"无名路"
     */
    std::string name;

    /**
     * @brief 途经点序号，从 0 开始，标识该路段所属的途经点区间
     */
    int legIndex = 0;

    /**
     * @brief 道路类型（0：高速路，1：城市高速路，2：国道，3：省道，4：县道，5：乡镇村道，6：其他道路，7：九级路，8：航线(轮渡)，9：行人道路）
     */
    int roadType = 0;

    /**
     * @brief 路段收费 单位： 元
     */
    int toll = 0;

    /**
     * @brief 路段收费路程 单位： 米
     */
    int tollDistance = 0;

    /**
     * @brief 收费站名称，仅进出收费站的路段有值
     */
    std::string tollGateName;

    /**
     * @brief 收费站位置，仅 tollGateName 非空时有效
     */
    Coordinate tollGateLocation;

    /**
     * @brief 路段途经的城市编码，多个以英文逗号分隔
     */
    std::string adcodes;

    /**
     * @brief 路段路况详情
     */
    std::vector<MotorcycleTrafficCondition> trafficConditions;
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
