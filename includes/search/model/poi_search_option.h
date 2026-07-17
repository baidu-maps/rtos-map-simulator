//
//  poi_search_option.h
//  Search
//
//  Created by zhangbaojin on 2023/8/18.
//

#ifndef POI_SEARCH_OPTION_H
#define POI_SEARCH_OPTION_H

#include <string>
#include <vector>

#include "common/coordinate.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @enum POI_INDUSTRY_TYPE
 * @brief 检索过滤条件中的POI的行业类型
 */
enum class POI_INDUSTRY_TYPE
{
    /**
     * @brief 宾馆
     */
    HOTEL = 1,

    /**
     * @brief 餐饮
     */
    CATER,

    /**
     * @brief 生活娱乐
     */
    LIFE
};

/**
 * @enum POI_SORT_BASIS_TYPE
 * @brief 检索过滤条件中的排序依据类型
 * 类型整体分为宾馆行业、餐饮行业、生活娱乐行业3大类
 */
enum class POI_SORT_BASIS_TYPE
{
    /**
     * @brief 宾馆行业，默认排序
     */
    HOTEL_DEFAULT = 1,

    /**
     * @brief 宾馆行业，按价格排序
     */
    HOTEL_PRICE,

    /**
     * @brief 宾馆行业，按距离排序（只对周边检索有效）
     */
    HOTEL_DISTANCE,

    /**
     * @brief 宾馆行业，按好评排序
     */
    HOTEL_TOTAL_SCORE,

    /**
     * @brief 宾馆行业，按星级排序
     */
    HOTEL_LEVEL,

    /**
     * @brief 宾馆行业，按卫生排序
     */
    HOTEL_HEALTH_SCORE,

    /**
     * @brief 餐饮行业，默认排序
     */
    CATER_DEFAULT = 10,

    /**
     * @brief 餐饮行业，按价格排序
     */
    CATER_PRICE,

    /**
     * @brief 餐饮行业，按距离排序（只对周边检索有效）
     */
    CATER_DISTANCE,

    /**
     * @brief 餐饮行业，按口味排序
     */
    CATER_TASTE_RATING,

    /**
     * @brief 餐饮行业，按好评排序
     */
    CATER_OVERALL_RATING,

    /**
     * @brief 餐饮行业，按服务排序
     */
    CATER_SERVICE_RATING,

    /**
     * @brief 生活娱乐行业，默认排序
     */
    LIFE_DEFAULT = 20,

    /**
     * @brief 生活娱乐行业，按价格排序
     */
    LIFE_PRICE,

    /**
     * @brief 生活娱乐行业，按距离排序（只对周边检索有效）
     */
    LIFE_DISTANCE,

    /**
     * @brief 生活娱乐行业，按好评排序
     */
    LIFE_OVERALL_RATING,

    /**
     * @brief 生活娱乐行业，按服务排序
     */
    LIFE_COMMENT_NUMBER
};

/**
 * @enum POI_SORT_RULE_TYPE
 * @brief POI检索排序规则
 */
enum class POI_SORT_RULE_TYPE
{
    /**
     * @brief 从高到底，降序排列
     */
    DESCENDING = 0,

    /**
     * @brief 从低到高，升序排列
     */
    ASCENDING
};

/**
 * @enum POI_SEARCH_SCOPE_TYPE
 * @brief POI检索结果详细程度
 */
enum class POI_SEARCH_SCOPE_TYPE
{
    /**
     * @brief 基本信息
     */
    BASIC_INFORMATION = 1,

    /**
     * @brief 详细信息
     */
    DETAIL_INFORMATION
};

/**
 * @class PoiSearchFilter
 * @brief POI检索过滤条件类
 */
class PoiSearchFilter
{
public:
    PoiSearchFilter();
    ~PoiSearchFilter();
    /**
     * @brief POI所属行业类型
     * 设置该字段可提高检索速度和过滤经度
     */
    POI_INDUSTRY_TYPE industryType;

    /**
     * @brief 排序依据
     * 根据industryType字段指定的行业类型不同，此字段应设置为对应行业的依据值
     * 比如industryType字段的值为CATER，则此字段应选择CATER_XXX对应的枚举值
     */
    POI_SORT_BASIS_TYPE sortBasis;

    /**
     * @brief 排序规则
     */
    POI_SORT_RULE_TYPE sortRule;

    /**
     * @brief 是否有团购
     */
    bool isGroupon;

    /**
     * @brief 是否有打折
     */
    bool isDiscount;
};

/**
 * @class PoiSearchOptionCommon
 * @brief POI检索选项的公共基类
 *
 * 该类包含了所有POI检索选项类共享的属性和方法。
 */
class PoiSearchOptionCommon
{
public:
    PoiSearchOptionCommon();
    ~PoiSearchOptionCommon();
    /**
     * @brief 检索结果详细程度 默认为POI_SEARCH_SCOPE_TYPE::BASIC_INFORMATION
     */
    POI_SEARCH_SCOPE_TYPE scope;

    /**
     * @brief 检索过滤条件。scope字段为POI_SEARCH_SCOPE_TYPE::DETAIL_INFORMATION时，filter字段才有效
     */
    PoiSearchFilter filter;

    /**
     * @brief 分页页码，默认为0,0代表第一页，1代表第二页，以此类推
     */
    int pageIndex;

    /**
     * @brief 单次召回POI数量，默认为10条记录，最大返回20条。
     */
    int pageSize;

    /**
     * @brief 可选。是否召回国标行政区划编码，默认false:不召回。
     */
    bool extensionsAdcode;
};

/**
 * @class PoiCitySearchOption
 * @brief POI城市检索类
 */
class PoiCitySearchOption : public PoiSearchOptionCommon
{
public:
    PoiCitySearchOption();
    ~PoiCitySearchOption();
    /**
     * @brief 检索关键字，必选。举例：天安门
     */
    std::string keyword;

    /**
     * @brief 检索分类，与keyword字段组合进行检索，多个分类以","分隔。举例：美食,酒店
     */
    std::vector<std::string> tags;

    /**
     * @brief 区域名称(市或区的名字，如北京市，海淀区)或区域编码，必选
     */
    std::string city;

    /**
     * @brief 区域数据返回限制，可选，为true时，仅返回city对应区域内数据
     */
    bool isCityLimit;
};

/**
 * @class PoiNearbySearchOption
 * @brief POI周边检索类
 */
class PoiNearbySearchOption : public PoiSearchOptionCommon
{
public:
    PoiNearbySearchOption();
    ~PoiNearbySearchOption();

    /**
     * @brief 检索关键字，必选。
     *
     * 在周边检索中关键字为数组类型，可以支持多个关键字并集检索，如银行和酒店。每个关键字对应数组一个元素。
     * 最多支持10个关键字。
     */
    std::vector<std::string> keywords;

    /**
     * @brief 检索分类，可选。
     *
     * 该字段与keywords字段组合进行检索。
     * 支持多个分类，如美食和酒店。每个分类对应数组中一个元素
     */
    std::vector<std::string> tags;

    /**
     * @brief 检索中心点的经纬度，必选
     */
    Coordinate location;

    /**
     * @brief 检索半径，可选，单位是米。
     *
     * 当半径过大，超过中心点所在城市边界时，会变为城市范围检索，检索范围为中心点所在城市
     */
    int radius;

    /**
     * @brief 是否严格限定召回结果在设置检索半径范围内。默认值为false。
     *
     * 值为true代表检索结果严格限定在半径范围内；值为false时不严格限定。
     * 注意：值为true时会影响返回结果中total准确性及每页召回poi数量，我们会逐步解决此类问题。
     */
    bool isRadiusLimit;
};

/**
 * @class PoiBoundSearchOption
 * @brief POI矩形区域检索类
 */
class PoiBoundSearchOption : public PoiSearchOptionCommon
{
public:
    PoiBoundSearchOption();
    ~PoiBoundSearchOption();

    /**
     * @brief 检索关键字，必选。
     *
     * 在矩形检索中关键字为数组类型，可以支持多个关键字并集检索，如银行和酒店。每个关键字对应数组一个元素。
     * 最多支持10个关键字。
     */
    std::vector<std::string> keywords;

    /**
     * @brief 检索分类，可选。
     *
     * 该字段与keywords字段组合进行检索。
     * 支持多个分类，如美食和酒店。每个分类对应数组中一个元素
     */
    std::vector<std::string> tags;

    /**
     * @brief 矩形检索区域的左下角经纬度坐标，必选
     */
    Coordinate leftBottom;

    /**
     * @brief 矩形检索区域的右上角经纬度坐标，必选
     */
    Coordinate rightTop;
};

/**
 * @class PoiDetailSearchOption
 * @brief POI详情检索信息类
 */
class PoiDetailSearchOption
{
public:
    PoiDetailSearchOption();
    ~PoiDetailSearchOption();
    /**
     * @brief POI的唯一标识符集合，必选
     * 注：从POI检索的返回结果PoiInfo里获取。
     */
    std::vector<std::string> poiUIDs;

    /**
     * @brief 检索结果详细程度
     * 默认为POI_SEARCH_SCOPE_TYPE::BASIC_INFORMATION
     */
    POI_SEARCH_SCOPE_TYPE scope;

    /**
     * @brief 可选。是否召回国标行政区划编码
     * 默认false:不召回。
     */
    bool extensionsAdcode;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /* POI_SEARCH_OPTION_H */
