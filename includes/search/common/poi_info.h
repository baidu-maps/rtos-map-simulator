//
//  poi_info.h
//  Search
//
//  Created by zhangbaojin on 2023/8/18.
//

#ifndef POI_INFO_H
#define POI_INFO_H

#include <string>
#include <vector>

#include "coordinate.h"
#include "../search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN

class PoiDetailInfo;
class PoiDetailChildrenInfo;

/**
 * @class PoiDetailInfo
 * @brief POI详情信息类
 */
class PoiDetailInfo
{
public:
    /** @brief 距离中心点的距离，圆形区域检索时返回 */
    int distance;

    /** @brief POI类型："hotel","cater","life"等 */
    std::string type;

    /** @brief POI标签 */
    std::string tag;

    /** @brief POI对应的导航引导点坐标。大型面状POI的导航引导点，一般为各类出入口，方便结合导航、路线规划等服务使用 */
    Coordinate naviLocation;

    /** @brief POI详情页URL */
    std::string detailURL;

    /** @brief POI商户的价格 */
    double price;

    /** @brief POI营业时间 */
    std::string openingHours;

    /** @brief POI总体评分 */
    double overallRating;

    /** @brief POI口味评分 */
    double tasteRating;

    /** @brief POI服务评分 */
    double serviceRating;

    /** @brief POI环境评分 */
    double environmentRating;

    /** @brief POI星级（设备）评分 */
    double facilityRating;

    /** @brief POI卫生评分 */
    double hygieneRating;

    /** @brief POI技术评分 */
    double technologyRating;

    /** @brief POI图片数目 */
    int imageNumber;

    /** @brief POI团购数目 */
    int grouponNumber;

    /** @brief POI优惠数目 */
    int discountNumber;

    /** @brief POI评论数目 */
    int commentNumber;

    /** @brief POI收藏数目 */
    int favoriteNumber;

    /** @brief POI签到数目 */
    int checkInNumber;

    /** @brief POI详情子节点信息，默认不返回，需要权限。 */
    std::vector<PoiDetailChildrenInfo> children;

    PoiDetailInfo();
    ~PoiDetailInfo();
};

/**
 * @class PoiDetailChildrenInfo
 * @brief POI详情子节点信息类，需要权限（使用带有此权限的AK）
 */
class PoiDetailChildrenInfo
{
public:
    /** @brief poi子点uid */
    std::string uid;

    /** @brief poi子点名称 */
    std::string name;

    /** @brief poi子点简称 */
    std::string showName;

    /** @brief poi子点类别 */
    std::string tag;

    /** @brief poi子节点经纬度 */
    Coordinate pt;

    /** @brief poi子点地址 */
    std::string address;

    PoiDetailChildrenInfo();
    ~PoiDetailChildrenInfo();
};

/**
 * @class PoiInfo
 * @brief POI信息类
 */
class PoiInfo
{
public:
    /** @brief POI名称 */
    std::string name;

    /** @brief POI坐标 */
    Coordinate pt;

    /** @brief POI地址信息 */
    std::string address;

    /** @brief POI电话号码 */
    std::string phone;

    /** @brief POI唯一标识符uid */
    std::string uid;

    /** @brief POI所在省份 */
    std::string province;

    /** @brief POI所在城市 */
    std::string city;

    /** @brief POI所在行政区域 */
    std::string area;

    /** @brief POI对应的街景图ID */
    std::string streetID;

    /** @brief POI类别 */
    std::string tag;

    /** @brief POI是否有详情信息 */
    bool hasDetailInfo;

    /** @brief POI详情信息 */
    PoiDetailInfo detailInfo;

    /** @brief 和当前坐标点的方向 */
    std::string direction;

    /** @brief 距离坐标点距离 */
    int distance;

    /** @brief 邮编 */
    std::string zipCode;

    //  /** @brief 该POI对应的父POI */
    //  PoiInfo parentPOI;

    /** @brief POI行政区划代码 */
    std::string adcode;

    PoiInfo();
    ~PoiInfo();
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* POI_INFO_H */
