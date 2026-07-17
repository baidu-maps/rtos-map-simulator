//
//  geocode_search_option.h
//  Search
//
//  Created by zhangbaojin on 2023/8/18.
//

#ifndef GEOCODE_SEARCH_OPTION_H
#define GEOCODE_SEARCH_OPTION_H

// 本文件中包含了 正/反地理编码服务 的请求参数信息类
#include <string>
#include <vector>

#include "common/coordinate.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class GeoCodeSearchOption
 * @brief 正地理编码参数信息类
 */
class GeoCodeSearchOption
{
public:
    GeoCodeSearchOption();
    ~GeoCodeSearchOption();
    /**
     * @brief 待解析的地址。必选。
     * 可以输入2种样式的值，分别是：
     * 1、标准的结构化地址信息，如北京市海淀区上地十街十号 【推荐，地址结构越完整，解析精度越高】
     * 2、支持“*路与*路交叉口”描述方式，如北一环路和阜阳路的交叉路口
     * 注意：第二种方式并不总是有返回结果，只有当地址库中存在该地址描述时才有返回。
     */
    std::string address;

    /**
     * @brief 地址所在的城市名。可选。
     * 用于指定上述地址所在的城市，当多个城市都有上述地址时，该参数起到过滤作用。
     * 注意：指定该字段，不会限制坐标召回城市。
     */
    std::string city;
};

/**
 * @class ReverseGeoCodeSearchOption
 * @brief 反地理编码参数信息类
 */
class ReverseGeoCodeSearchOption
{
public:
    ReverseGeoCodeSearchOption();
    ~ReverseGeoCodeSearchOption();
    /**
     * @brief 待解析的经纬度坐标（必选）
     */
    Coordinate location;

    /**
     * @brief 是否访问最新版行政区划数据（仅对中国数据生效） V3没用了
     */
    // bool isLatestAdmin;

    /**
     * @brief 设置POI召回半径，允许设置区间为0-1000米，超过1000米按1000米召回，默认为1000米
     */
    int radius;

    /**
     * @brief POI类型，多个用","分隔。例如：美食,酒店
     */
    std::vector<std::string> tags;

    /**
     * @brief 当取值为true时，召回坐标周围最近的3条道路数据。默认NO
     */
    bool extensionsRoad;

    /**
     * @brief 设置每页容量，允许设置区间为0-100，默认为10条
     */
    // int pageSize;

    /**
     * @brief 分页编号
     */
    // int pageNum;

    int extensionsPoi;

    int regionDataSource;

    int entirePoi;

    std::string sortStrategy;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* GEOCODE_SEARCH_OPTION_H */
