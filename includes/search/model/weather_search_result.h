//
//  weather_search_result.h
//  Search
//
//  Created by zhangbaojin on 2023/10/19.
//

#ifndef WEATHER_SEARCH_RESULT_H
#define WEATHER_SEARCH_RESULT_H

#include <string>
#include <vector>

#include "common/coordinate.h"
#include "search_namespace.h"

NAMESPACE_BAIDU_SEARCH_USE
NAMESPACE_BAIDU_SEARCH_BEGIN
/**
 * @class WeatherSearchNow
 * @brief 天气实况数据类
 */
class WeatherSearchNow
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchNow();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchNow();
    /**
     * @brief 相对湿度(%)
     */
    int relativeHumidity;
    /**
     * @brief 体感温度(℃)
     */
    int sensoryTemp;
    /**
     * @brief 天气现象
     */
    std::string phenomenon;
    /**
     * @brief 风向描述
     */
    std::string windDirection;
    /**
     * @brief 数据更新时间，北京时间
     */
    std::string updateTime;
    /**
     * @brief 温度（℃）
     */
    int temperature;
    /**
     * @brief 风力等级
     */
    std::string windPower;
    /**
     * @brief 云量(%)，高级字段
     */
    int clouds;
    /**
     * @brief 1小时累计降水量(mm)，高级字段
     */
    float hourlyPrecipitation;
    /**
     * @brief 能见度(m)，高级字段
     */
    int visibility;
    /**
     * @brief 臭氧浓度(μg/m3)，高级字段，仅国内支持
     */
    int O3;
    /**
     * @brief pm2.5浓度(μg/m3)，高级字段，仅国内支持
     */
    int PM2_5;
    /**
     * @brief 二氧化氮浓度(μg/m3)，高级字段，仅国内支持
     */
    int NO2;
    /**
     * @brief 二氧化硫浓度(μg/m3)，高级字段，仅国内支持
     */
    int SO2;
    /**
     * @brief 空气质量指数数值，高级字段，仅国内支持
     */
    int airQualityIndex;
    /**
     * @brief pm10浓度(μg/m3)，高级字段，仅国内支持
     */
    int PM10;
    /**
     * @brief 一氧化碳浓度(mg/m3)，高级字段，仅国内支持
     */
    float CO;
};

/**
 * @class WeatherSearchLocation
 * @brief 地理位置信息类
 */
class WeatherSearchLocation
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchLocation();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchLocation();
    /**
     * @brief 国家名称
     */
    std::string country;
    /**
     * @brief 省份名称
     */
    std::string province;
    /**
     * @brief 城市名称
     */
    std::string city;
    /**
     * @brief 区县名称
     */
    std::string districtName;
    /**
     * @brief 区县id
     */
    std::string districtID;
};

/**
 * @class WeatherSearchForecasts
 * @brief 未来5天预报数据类
 */
class WeatherSearchForecasts
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchForecasts();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchForecasts();
    /**
     * @brief 日期，北京时区
     */
    std::string date;
    /**
     * @brief 星期，北京时区
     */
    std::string week;
    /**
     * @brief 最低温度(℃)
     */
    int lowestTemp;
    /**
     * @brief 最高温度(℃)
     */
    int highestTemp;
    /**
     * @brief 白天风力
     */
    std::string windPowerDay;
    /**
     * @brief 晚上风力
     */
    std::string windPowerNight;
    /**
     * @brief 白天风向
     */
    std::string windDirectionDay;
    /**
     * @brief 晚上风向
     */
    std::string windDirectionrNight;
    /**
     * @brief 白天天气现象
     */
    std::string phenomenonDay;
    /**
     * @brief 晚上天气现象
     */
    std::string phenomenonNight;
    /**
     * @brief 空气质量指数数值，高级字段
     */
    int airQualityIndex;
};

/**
 * @class WeatherSearchIndexes
 * @brief 生活指数数据类
 */
class WeatherSearchIndexes
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchIndexes();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchIndexes();
    /**
     * @brief 生活指数中文名称，高级字段
     */
    std::string name;
    /**
     * @brief 生活指数概要说明，高级字段
     */
    std::string brief;
    /**
     * @brief 生活指数详细说明，高级字段
     */
    std::string detail;
};

/**
 * @class WeatherSearchForecastForHours
 * @brief 未来24小时逐小时预报
 */
class WeatherSearchForecastForHours
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchForecastForHours();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchForecastForHours();
    /**
     * @brief 相对湿度(%)，高级字段
     */
    int relativeHumidity;
    /**
     * @brief 数据时间，高级字段
     */
    std::string dataTime;
    /**
     * @brief 风向描述，高级字段
     */
    std::string windDirection;
    /**
     * @brief 风力等级，高级字段
     */
    std::string windPower;
    /**
     * @brief 温度(℃)，高级字段
     */
    int temperature;
    /**
     * @brief 云量(%)，高级字段
     */
    int clouds;
    /**
     * @brief 天气现象，高级字段
     */
    std::string phenomenon;
    /**
     * @brief 1小时累计降水量(mm)，高级字段
     */
    int hourlyPrecipitation;
};

/**
 * @class WeatherSearchAlerts
 * @brief 气象预警数据类
 */
class WeatherSearchAlerts
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchAlerts();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchAlerts();
    /**
     * @brief 预警事件类型，高级字段
     */
    std::string type;
    /**
     * @brief 预警事件等级，高级字段
     */
    std::string level;
    /**
     * @brief 预警标题，高级字段
     */
    std::string title;
    /**
     * @brief 预警详细提示信息，高级字段
     */
    std::string desc;
};

/**
 * @class WeatherSearchResult
 * @brief 天气服务结果
 */
class WeatherSearchResult
{
public:
    /**
     * @brief 构造函数
     */
    WeatherSearchResult();
    /**
     * @brief 析构函数
     */
    ~WeatherSearchResult();
    /**
     * @brief 天气实况数据
     */
    WeatherSearchNow realTimeWeather;
    /**
     * @brief 地理位置信息
     */
    WeatherSearchLocation location;
    /**
     * @brief 未来5天预报数据
     */
    std::vector<WeatherSearchForecasts> forecasts;
    /**
     * @brief 未来24小时逐小时预报，高级字段
     */
    std::vector<WeatherSearchForecastForHours> forecastHours;
    /**
     * @brief 生活指数数据，高级字段
     */
    std::vector<WeatherSearchIndexes> lifeIndexes;
    /**
     * @brief 气象预警数据，高级字段
     */
    std::vector<WeatherSearchAlerts> weatherAlerts;
};
NAMESPACE_BAIDU_SEARCH_END
#endif /*  WEATHER_SEARCH_RESULT_H */
