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
 * @class MotorcycleSearchOption
 * @brief 摩托车查询基础信息类
 */
class MotorcycleSearchOption : public RouteSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    MotorcycleSearchOption();
    /**
     * @brief 析构函数
     */
    ~MotorcycleSearchOption();

    /**
     * @brief 途经点（仅坐标生效），最多 18 个
     */
    std::vector<PlanNode> wayPointsArray;

    /**
     * @brief 算路策略，默认 0
     * 0：默认，3：不走高速，4：高速优先，5：躲避拥堵，6：少收费，7：躲避拥堵&高速优先，
     * 8：躲避拥堵&不走高速，9：躲避拥堵&少收费，10：躲避拥堵&不走高速&少收费，11：不走高速&少收费
     */
    int tactics = 0;

    /**
     * @brief 车牌号，如"京A00022"，用于规避车牌限行路段；为空则不规避
     */
    std::string plateNumber;

    /**
     * @brief 摩托车排量 单位：cc，取值 [0,10000]；小于 0 表示不设置
     */
    int displacement = -1;

    /**
     * @brief 起点车头方向（与正北方向顺时针夹角），取值 [0,359]；小于 0 表示不设置
     */
    int gpsDirection = -1;

    /**
     * @brief 起点定位精度，取值 [0,2000]，配合 gpsDirection 使用；小于 0 表示不设置
     */
    float radius = -1.0f;

    /**
     * @brief 起点行驶速度 单位：米/秒，配合 gpsDirection 使用（大于 1.5 时采用车头方向）；小于 0 表示不设置
     */
    float speed = -1.0f;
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
