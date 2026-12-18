//
//  Location.h
//  Navi
//
//  Created by zhangbaojin on 2023/12/11.
//

#ifndef LOCATION_H
#define LOCATION_H

#include <string>
#include <cstdint>
#include "navi_define.h"
namespace baidu::rtos_map::navi::location
{
    /**
     * @class Location
     * @brief 位置信息类
     */
    class Location
    {
    public:
        /**
         * @brief 默认构造函数
         */
        Location();

        /**
         * @brief 构造函数
         * @param latitude 经度，类型bd09
         * @param longitude 纬度，类型bd09
         */
        Location(double latitude, double longitude);
        
#ifdef __RTOS_NAVI_USE_SIMPLIFY_DATA__
        /**
         * @brief 构造函数
         * @param latitude_int 经度，类型bd09
         * @param longitude_int 纬度，类型bd09
         */
        Location(int latitude_int, int longitude_int);
#endif /* __RTOS_NAVI_USE_SIMPLIFY_DATA__ */

        /**
         * @brief 构造函数
         * @param latitude 经度
         * @param longitude 纬度
         * @param time 时间戳
         * @param direction 方向，范围: 0.0 - 359.9 degrees, 0 being true North
         * @param altitude 海拔
         * @param confidence 可信度
         * @param speed 速度，单位: m/s
         */
        Location(double latitude, double longitude, uint64_t time, double direction, double altitude, double confidence, double speed);
        
#ifdef __RTOS_NAVI_USE_SIMPLIFY_DATA__
        /**
         * @brief 构造函数
         * @param latitude_int 经度
         * @param longitude_int 纬度
         * @param time 时间戳
         * @param direction 方向，范围: 0.0 - 359.9 degrees, 0 being true North
         * @param altitude 海拔
         * @param confidence 可信度
         * @param speed 速度，单位: m/s
         */
        Location(int latitude_int, int longitude_int, uint64_t time, double direction, double altitude, double confidence, double speed);
#endif /* __RTOS_NAVI_USE_SIMPLIFY_DATA__ */

        /**
         * @brief 构造函数
         * @param jsonStr JSON字符串
         */
        Location(const std::string &jsonStr);

        /**
         * @brief 复制构造函数
         * @param other 另一个Location对象
         */
        Location(const Location &other) = default;

        /**
         * @brief 赋值运算符
         * @param other 另一个Location对象
         * @return 当前Location对象的引用
         */
        Location &operator=(const Location &other) = default;

        /**
         * @brief 析构函数
         */
        ~Location();

        /**
         * @brief 获取经度， 类型bd09
         * @return 经度
         */
        double getLatitude() const;

        /**
         * @brief 设置经度， 类型bd09
         * @param latitude 经度
         */
        void setLatitude(double latitude);

        /**
         * @brief 获取纬度， 类型bd09
         * @return 纬度
         */
        double getLongitude() const;

        /**
         * @brief 设置纬度， 类型bd09
         * @param longitude 纬度
         */
        void setLongitude(double longitude);

#ifdef __RTOS_NAVI_USE_SIMPLIFY_DATA__
        /**
         * @brief 获取经度， 类型bd09
         * @return 经度
         */
        int getLatitude_Int() const;

        /**
         * @brief 设置经度， 类型bd09
         * @param latitude_int 经度
         */
        void setLatitude_Int(int latitude_int);

        /**
         * @brief 获取纬度， 类型bd09
         * @return 纬度
         */
        int getLongitude_Int() const;

        /**
         * @brief 设置纬度， 类型bd09
         * @param longitude_int 纬度
         */
        void setLongitude_Int(int longitude_int);
#endif /* __RTOS_NAVI_USE_SIMPLIFY_DATA__ */
        
        /**
         * @brief 获取时间
         * @return 时间
         */
        uint64_t getTime() const;

        /**
         * @brief 设置时间
         * @param time 时间
         */
        void setTime(uint64_t time);

        /**
         * @brief 获取方向
         * @return 方向，范围: 0.0 - 359.9 degrees, 0 being true North
         */
        double getDirection() const;

        /**
         * @brief 设置方向
         * @param direction 方向，范围: 0.0 - 359.9 degrees, 0 being true North
         */
        void setDirection(double direction);

        /**
         * @brief 获取海拔
         * @return 海拔
         */
        double getAltitude() const;

        /**
         * @brief 设置海拔
         * @param altitude 海拔
         */
        void setAltitude(double altitude);

        /**
         * @brief 获取可信度
         * @return 可信度
         */
        double getConfidence() const;

        /**
         * @brief 设置可信度
         * @param confidence 可信度
         */
        void setConfidence(double confidence);

        /**
         * @brief 获取速度
         * @return 速度，单位: m/s
         */
        double getSpeed() const;

        /**
         * @brief 设置速度
         * @param speed 速度，单位: m/s
         */
        void setSpeed(double speed);

        /**
         * @brief 检查位置信息是否有效
         * @return 位置信息是否有效
         */
        bool isValid() const;
        /**
         * @brief 检查两个位置对象是否相等
         * @param location 另一个位置对象
         * @return 两个位置对象是否相等
         */
        bool isEqual(const Location &location) const;

        /**
         * @brief 将location的信息转换为JSON字符串
         * @return JSON字符串
         */
        std::string toJsonString() const;

    private:
        double latitude;   ///< 经度，类型bd09
        double longitude;  ///< 纬度，类型bd09

#ifdef __RTOS_NAVI_USE_SIMPLIFY_DATA__
        int latitude_int;   ///< 经度，类型bd09
        int longitude_int;  ///< 纬度，类型bd09
#endif /* __RTOS_NAVI_USE_SIMPLIFY_DATA__ */
        
        uint64_t time;     ///< 时间戳，单位毫秒（与 CVClock::GetMillisecond 一致）
        double direction;  ///< 方向，范围: 0.0 - 359.9 degrees, 0 being true North
        double altitude;   ///< 海拔
        double confidence; ///< 可信度
        double speed;      ///< 速度，单位: m/s
    };
}
#endif /* LOCATION_H */
