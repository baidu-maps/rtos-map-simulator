//
//  search_api.h
//  Search
//
//  Created by design team on 2026/1/13.
//  Unified API layer for search functionality
//

#ifndef SEARCH_API_H
#define SEARCH_API_H

#include <string>
#include <functional>
#include <memory>

#include "search_namespace.h"

// 依赖搜索选项和结果模型
#include "model/poi_search_option.h"
#include "model/poi_search_result.h"
#include "model/route_search_option.h"
#include "model/route_search_result.h"
#include "model/guidebook_search_option.h"
#include "model/guidebook_search_result.h"
#include "model/geocode_search_option.h"
#include "model/geocode_search_result.h"
#include "model/busline_search_option.h"
#include "model/busline_search_result.h"
#include "model/district_search_option.h"
#include "model/district_search_result.h"
#include "model/suggestion_search_option.h"
#include "model/suggestion_search_result.h"
#include "model/weather_search_option.h"
#include "model/weather_search_result.h"
#include "common/search_error_code.h"

NAMESPACE_BAIDU_SEARCH_BEGIN

/**
 * @brief POI 搜索回调函数类型
 */
using PoiSearchCallback = std::function<void(
    void *search,
    PoiSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief POI 详情搜索回调函数类型
 */
using PoiDetailSearchCallback = std::function<void(
    void *search,
    PoiDetailSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 步行路线搜索回调函数类型
 */
using WalkingSearchCallback = std::function<void(
    void *search,
    WalkingSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 骑行路线搜索回调函数类型
 */
using RidingSearchCallback = std::function<void(
    void *search,
    RidingSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 公交路线搜索回调函数类型
 */
using TransitSearchCallback = std::function<void(
    void *search,
    TransitSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 摩托车路线搜索回调函数类型
 */
using MotorcycleSearchCallback = std::function<void(
    void *search,
    MotorcycleSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 步行路线规划 (qt=walkplan) 搜索回调函数类型
 */
using WalkPlanSearchCallback = std::function<void(
    void *search,
    WalkPlanSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

using WalkPlanListSearchCallback = std::function<void(
    void *search,
    std::vector<WalkPlanSearchResult> *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 路书列表 搜索回调函数类型
 */
using GuideBookListSearchCallback = std::function<void(
    void *search,
    GuideBookListSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 地理编码搜索回调函数类型
 */
using GeoCodeSearchCallback = std::function<void(
    void *search,
    GeoCodeSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 逆地理编码搜索回调函数类型
 */
using ReverseGeoCodeSearchCallback = std::function<void(
    void *search,
    ReverseGeoCodeSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 公交线路搜索回调函数类型
 */
using BuslineSearchCallback = std::function<void(
    void *search,
    BuslineSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 行政区划搜索回调函数类型
 */
using DistrictSearchCallback = std::function<void(
    void *search,
    DistrictSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 建议搜索回调函数类型
 */
using SuggestionSearchCallback = std::function<void(
    void *search,
    SuggestionSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @brief 天气搜索回调函数类型
 */
using WeatherSearchCallback = std::function<void(
    void *search,
    WeatherSearchResult *result,
    SEARCH_ERROR_CODE errorCode,
    const std::string &json)>;

/**
 * @class SearchApi
 * @brief 统一搜索 API 接口
 *
 * 提供所有搜索功能的单一入口，包括：
 * - POI 搜索（城市、周边、详情、矩形范围）
 * - 路线搜索（步行、骑行、公交、简要模式）
 * - 地理编码（正向地理编码、逆向地理编码）
 * - 公交线路搜索
 * - 行政区划搜索
 * - 建议搜索
 * - 天气搜索
 */
class SearchApi
{
public:
    /**
     * @brief 获取单例实例
     * @return 返回 SearchApi 单例引用
     */
    static SearchApi& GetInstance();

    // ---- POI 搜索族 ----

    /**
     * @brief 城市 POI 搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void PoiCitySearch(const PoiCitySearchOption& option, PoiSearchCallback callback);

    /**
     * @brief 周边 POI 搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void PoiNearbySearch(const PoiNearbySearchOption& option, PoiSearchCallback callback);

    /**
     * @brief 矩形范围 POI 搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void PoiBoundSearch(const PoiBoundSearchOption& option, PoiSearchCallback callback);

    /**
     * @brief POI 详情搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void PoiDetailSearch(const PoiDetailSearchOption& option, PoiDetailSearchCallback callback);

    // ---- 路线搜索族 ----

    /**
     * @brief 步行路线搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteWalkingSearch(const WalkingSearchOption& option, WalkingSearchCallback callback);

    /**
     * @brief 骑行路线搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteRidingSearch(const RidingSearchOption& option, RidingSearchCallback callback);

    /**
     * @brief 公交路线搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteTransitSearch(const TransitSearchOption& option, TransitSearchCallback callback);

    /**
     * @brief 步行路线简要搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteSimpleWalkingSearch(const WalkingSearchOption& option, WalkingSearchCallback callback);

    /**
     * @brief 骑行路线简要搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteSimpleRidingSearch(const RidingSearchOption& option, RidingSearchCallback callback);

    /**
     * @brief 公交路线简要搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteSimpleTransitSearch(const TransitSearchOption& option, TransitSearchCallback callback);

    /**
     * @brief 摩托车路线搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteMotorcycleSearch(const MotorcycleSearchOption& option, MotorcycleSearchCallback callback);

    /**
     * @brief 摩托车路线简要搜索（生成预览所需的路线数据/geojson 文件）
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void RouteSimpleMotorcycleSearch(const MotorcycleSearchOption& option, MotorcycleSearchCallback callback);

    /**
     * @brief 路书 (qt=walkplan)
     * @param option 规划参数（sn/en、距离分段、版本等）
     * @param callback 检索结果回调
     */
    void RouteWalkPlanSearch(const WalkPlanSearchOption& option, WalkPlanSearchCallback callback);

    /**
     * @brief 路书检索
     * @param option 路书url
     * @param callback 检索结果回调
     */
    void RouteWalkPlanListSearch(const WalkPlanPbUrlSearchOption& option, WalkPlanListSearchCallback callback);

    /**
     * @brief 路书列表检索
     * @param option 列表请求参数
     * @param callback 检索结果回调
     */
    void GuideBookListSearch(const GuideBookListSearchOption& option, GuideBookListSearchCallback callback);

    // ---- 地理编码族 ----

    /**
     * @brief 地址地理编码搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void GeoCodeSearch(const GeoCodeSearchOption& option, GeoCodeSearchCallback callback);

    /**
     * @brief 坐标反向地理编码搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void ReverseGeoCodeSearch(const ReverseGeoCodeSearchOption& option, ReverseGeoCodeSearchCallback callback);

    // ---- 其他搜索 ----

    /**
     * @brief 公交线路搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void BuslineSearch(const BuslineSearchOption& option, BuslineSearchCallback callback);

    /**
     * @brief 行政区划搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void DistrictSearch(const DistrictSearchOption& option, DistrictSearchCallback callback);

    /**
     * @brief 建议搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void SuggestionSearch(const SuggestionSearchOption& option, SuggestionSearchCallback callback);

    /**
     * @brief 天气搜索
     * @param option 搜索选项
     * @param callback 搜索结果回调
     */
    void WeatherSearch(const WeatherSearchOption& option, WeatherSearchCallback callback);

    // ---- 配置方法 ----

    /**
     * @brief 设置搜索请求超时时间
     * @param timeoutMs 超时时间（毫秒）
     */
    void SetRequestTimeout(int timeoutMs);

    /**
     * @brief 启用或禁用搜索结果缓存
     * @param enable 是否启用缓存
     */
    void EnableCache(bool enable);

    /**
     * @brief 设置搜索结果缓存目录
     * @param path 缓存目录路径
     */
    void SetCacheDir(const std::string& path);
    
private:
    /**
     * @brief 私有默认构造函数
     */
    SearchApi() = default;

    /**
     * @brief 私有析构函数
     */
    ~SearchApi() = default;

    /**
     * @brief 禁止复制构造
     */
    SearchApi(const SearchApi&) = delete;

    /**
     * @brief 禁止赋值操作
     */
    SearchApi& operator=(const SearchApi&) = delete;
};

NAMESPACE_BAIDU_SEARCH_END

#endif // SEARCH_API_H
