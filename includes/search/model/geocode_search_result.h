//
//  geocode_search_result.h
//  Search
//
//  Created by zhangbaojin on 2023/8/18.
//

#ifndef GEOCODE_SEARCH_RESULT_H
#define GEOCODE_SEARCH_RESULT_H

#include <string>
#include <vector>

#include "common/coordinate.h"
#include "common/poi_info.h"
#include "common/address_component.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class GeoCodeSearchResult
 * @brief 地址编码结果类
 */
class GeoCodeSearchResult
{
public:
    GeoCodeSearchResult();
    ~GeoCodeSearchResult();
    /**
     * @brief 地址对应的经纬度坐标
     */
    Coordinate location;

    /**
     * @brief 是否是精准查找
     * @details 1为精确查找，即准确打点，0为不精确，即模糊打点
     */
    int precise;

    /**
     * @brief 可信度
     * @details 值范围0-100，数值越大，可信度越高，误差范围越小。大于80误差小于100m，该字段仅作参考，返回结果准确度主要参考precise参数
     */
    int confidence;

    /**
     * @brief 地址类型
     * @details 包含：UNKNOWN、国家、省、商圈、生活服务等等
     */
    std::string level;

    /**
     * @brief 语义理解度
     * @details 值范围0-100，数值越大，服务对输入地址文本的语义理解越完整。地址描述不完整或有歧义时该值偏低，官方推荐以此字段作为解析质量的判断依据
     */
    int comprehension;
};

/**
 * @class SearchRGCRegionInfo
 * @brief RGC检索结果归属区域面信息类
 */
class SearchRGCRegionInfo
{
public:
    SearchRGCRegionInfo();
    ~SearchRGCRegionInfo();
    /**
     * @brief 请求坐标与所归属区域面的相对位置关系
     */
    std::string regionDescription;

    /**
     * @brief 归属区域面名称
     */
    std::string regionName;

    /**
     * @brief 归属区域面类型
     */
    std::string regionTag;

    /**
     * @brief 归属区域面唯一标识
     */
    std::string regionUID;
};

/**
 * @class ReverseGeoCodeSearchResult
 * @brief 反地理编码结果类
 */
class ReverseGeoCodeSearchResult
{
public:
    ReverseGeoCodeSearchResult();
    ~ReverseGeoCodeSearchResult();
    /**
     * @brief 地址坐标
     */
    Coordinate location;

    /**
     * @brief 地址名称
     */
    std::string address;

    /**
     * @brief 商圈名称
     */
    std::string businessCircle;

    /**
     * @brief 层次化地址信息
     */
    AddressComponent addressDetail;

    /**
     * @brief 可信度，值范围0-100，数值越大，可信度越高，误差范围越小
     * 大于80误差小于100m，该字段仅作参考，返回结果准确度主要参考precise参数
     */
    int confidence;

    /**
     * @brief 地址周边POI信息，成员类型为PoiInfo
     */
    std::vector<PoiInfo> poiList;

    /**
     * @brief 地址所属区域面信息
     */
    std::vector<SearchRGCRegionInfo> poiRegions;

    /**
     * @brief 结合当前位置POI的语义化结果描述
     */
    std::string sematicDescription;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* GEOCODE_SEARCH_RESULT_H */
