//
//  weather_search_option.h
//  Search
//
//  Created by zhangbaojin on 2023/10/19.
//

#ifndef WEATHER_SEARCH_OPTION_H
#define WEATHER_SEARCH_OPTION_H

#include <string>
#include "common/coordinate.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @enum WeatherServerType
 * @brief 天气服务类型
 */
enum class WeatherServerType
{
    /**
     * @brief 国内
     */
    Default = 0,
    /**
     * @brief 海外
     */
    Abroad
};

/**
 * @enum RequestDataType
 * @brief 请求数据类型
 */
enum class WeatherDataType
{
    /**
     * @brief 实时天气预报
     */
    Now = 0,
    /**
     * @brief 未来五天天气预报
     */
    Forecasts,
    /**
     * @brief 按小时天气预报，高级字段
     */
    ForecastsForHour,
    /**
     * @brief 生活指数，仅支持国内，高级字段
     */
    LifeIndex,
    /**
     * @brief 天气事件预警，仅支持国内，高级字段
     */
    Alert,
    /**
     * @brief 以上全部，高级字段获取对应权限后可返回
     */
    All
};

/**
 * @enum LanguageType
 * @brief 语言类型
 */
enum class LanguageType
{
    /**
     * @brief 中文
     */
    Chinese = 0,
    /**
     * @brief 英文
     */
    English
};

/**
 * @class WeatherSearchOption
 * @brief 天气搜索选项类
 *开通高级权限： http://lbsyun.baidu.com/apiconsole/fankui#?typeOne=产品需求&typeTwo=高级服务
 *国内行政区域编码表：https://mapopen-website-wiki.cdn.bcebos.com/cityList/weather_district_id.csv
 *海外行政区域编码表：https://mapopen-website-wiki.cdn.bcebos.com/cityList/weather_aboard_district_id.xlsx
 *天气取值对照表：https://mapopen-website-wiki.cdn.bcebos.com/cityList/百度地图天气取值对照表(0410).xlsx
 */
class WeatherSearchOption
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchOption();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchOption();
    /**
     * @brief 区县的行政区划编码，和location二选一
     * @note 必选项
     */
    std::string districtID;
    /**
     * @brief 经纬度，高级字段，需要申请高级权限
     * @note 必选项
     */
    Coordinate location;
    /**
     * @brief 天气服务类型，默认国内
     * @note 可选项
     */
    WeatherServerType serverType;
    /**
     * @brief 请求数据类型，默认：WeatherDataTypeNow
     * @note 可选项
     */
    WeatherDataType dataType;
    /**
     * @brief 语言类型，默认中文。目前仅支持海外天气服务行政区划显示英文。
     * @note 可选项
     */
    LanguageType languageType;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /*  WEATHER_SEARCH_OPTION_H */
