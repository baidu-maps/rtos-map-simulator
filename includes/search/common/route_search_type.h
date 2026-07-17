//
//  route_search_type.h
//  Search
//
//  Created by zhangbaojin on 2023/10/25.
//

#ifndef ROUTE_SEARCH_TYPE_H
#define ROUTE_SEARCH_TYPE_H

#include <string>
#include <vector>

#include "poi_info.h"
#include "../search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @enum TransitStepType
 * @brief 路段类型枚举
 */
enum class TransitStepType
{
    /**
     * @brief 公交
     */
    BUSLINE = 0,
    /**
     * @brief 地铁
     */
    SUBWAY = 1,
    /**
     * @brief 步行
     */
    WAKLING = 2
};

/**
 * @enum TransitPolicy
 * @brief 公共交通换乘策略
 */
enum class TransitPolicy
{
    /**
     * @brief 较快捷(公交)
     */
    TIME_FIRST = 3,
    /**
     * @brief 少换乘(公交)
     */
    TRANSFER_FIRST = 4,
    /**
     * @brief 少步行(公交)
     */
    WALK_FIRST = 5,
    /**
     * @brief 不坐地铁
     */
    NO_SUBWAY = 6
};

/**
 * @class TaxiInfo
 * @brief 打车信息类
 */
class TaxiInfo
{
public:
    /**
     * @brief 构造函数
     */
    TaxiInfo();
    /**
     * @brief 析构函数
     */
    ~TaxiInfo();
    /**
     * @brief 路线打车描述信息
     */
    std::string desc;

    /**
     * @brief 总路程，单位： 米
     */
    int distance;

    /**
     * @brief 总耗时，单位： 秒
     */
    int duration;

    /**
     * @brief 每千米单价(白天)，单位 元
     */
    float perKMPrice;

    /**
     * @brief 起步价(白天)，单位 元
     */
    float startPrice;

    /**
     * @brief 总价(预估) , 单位： 元
     */
    int totalPrice;
};

/**
 * @class VehicleInfo
 * @brief 路线换乘方案里的交通工具信息类
 */
class VehicleInfo
{
public:
    /**
     * @brief 构造函数
     */
    VehicleInfo();
    /**
     * @brief 析构函数
     */
    ~VehicleInfo();
    /**
     * @brief 该交通路线的标识
     */
    std::string uid;

    /**
     * @brief 该交通路线的名称
     */
    std::string title;

    /**
     * @brief 该交通路线的所乘站数
     */
    int passStationNum;

    /**
     * @brief 该交通路线的全程价格
     */
    int totalPrice;

    /**
     * @brief 该交通路线的所乘区间的区间价格
     */
    int zonePrice;
};

/**
 * @class Time
 * @brief 此类代表一个时间段，每个属性都是一个时间段。
 */
class Time
{
public:
    /**
     * @brief 构造函数
     */
    Time();
    /**
     * @brief 析构函数
     */
    ~Time();
    /**
     * @brief 时间段，单位（天）
     */
    int dates;

    /**
     * @brief 时间段，单位（小时）
     */
    int hours;

    /**
     * @brief 时间段，单位（分）
     */
    int minutes;

    /**
     * @brief 时间段，单位（秒）
     */
    int seconds;
};

class CityListInfo;

/**
 * @class SuggestAddrInfo
 * @brief 路线搜索地址结果类.当输入的起点或终点有多个地点选择时，或者选定的城市没有此地点，但其它城市有(驾乘或步行)，返回该类的实例
 */
class SuggestAddrInfo
{
public:
    /**
     * @brief 构造函数
     */
    SuggestAddrInfo();

    /**
     * @brief 析构函数
     */
    ~SuggestAddrInfo();

    /**
     * @brief 起点POI列表，成员类型为PoiInfo
     */
    std::vector<PoiInfo> startPoiList;

    /**
     * @brief 起点城市列表，成员类型为CityListInfo,如果输入的地点在本城市没有而在其它城市有，则返回其它城市的信息
     */
    std::vector<CityListInfo> startCityList;

    /**
     * @brief 终点POI列表，成员类型为PoiInfo
     */
    std::vector<PoiInfo> endPoiList;

    /**
     * @brief 终点城市列表，成员类型为CityListInfo,如果输入的地点在本城市没有而在其它城市有，则返回其它城市的信息
     */
    std::vector<CityListInfo> endCityList;

    /**
     * @brief 途经点POI列表，成员类型为std::vector<PoiInfo>
     */
    std::vector<std::vector<PoiInfo>> wayPointPoiList;

    /**
     * @brief 途经点城市列表，成员类型为std::vector<CityListInfo>,如果输入的地点在本城市没有而在其它城市有，则返回其它城市的信息
     */
    std::vector<std::vector<CityListInfo>> wayPointCityList;
};

/**
 * @class CityListInfo
 * @brief 城市列表信息类
 */
class CityListInfo
{
public:
    /**
     * @brief 构造函数
     */
    CityListInfo();

    /**
     * @brief 析构函数
     */
    ~CityListInfo();

    /**
     * @brief 城市名称
     */
    std::string city;

    /**
     * @brief 该城市所含搜索结果数目
     */
    int num;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* ROUTE_SEARCH_TYPE_H */
