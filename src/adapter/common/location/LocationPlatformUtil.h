#pragma once
#include <functional>
#include <cstdint>

/**
 * @brief 定位平台工具函数返回值定义
 */
#define LOCATION_CALL_SUCC  0   // 定位调用成功
#define LOCATION_CALL_FAIL  -1  // 定位调用失败

/**
 * @brief 定位平台工具命名空间
 * 
 * 定义了定位相关的平台工具函数，各平台需要实现这些函数来提供具体的定位功能。
 * 这些函数是平台特定的，不同平台可以有不同的实现。
 */
namespace location_platform_util {
    /**
     * @brief 定位数据结构
     */
    struct LocationData {
        double longitude;      // 经度
        double latitude;       // 纬度
        float accuracy;        // 精度（米）
        double altitude;       // 海拔（米）
        float speed;           // 速度（米/秒）
        float heading;         // 方向（度）
        uint64_t timestamp;    // 时间戳
    };

    /**
     * @brief 定位数据回调函数类型
     */
    typedef std::function<void(const LocationData& data)> LocationDataCallback;
    /**
     * @brief 订阅定位数据
     * 
     * @param callback 定位数据回调函数
     * @param userData 用户数据指针
     * @return int 返回状态码，LOCATION_CALL_SUCC(0)表示成功，LOCATION_CALL_FAIL(-1)或其他非0值表示失败
     */
    int subscribeLocation(LocationDataCallback callback, void* userData);
    
    /**
     * @brief 取消订阅定位数据
     * 
     * @param callback 定位数据回调函数（用于匹配订阅）
     * @return int 返回状态码，LOCATION_CALL_SUCC(0)表示成功，LOCATION_CALL_FAIL(-1)或其他非0值表示失败
     */
    int unsubscribeLocation(LocationDataCallback callback);
    
    /**
     * @brief 单次请求定位数据
     * 
     * @param callback 定位数据回调函数（单次调用后自动清理）
     * @return int 返回状态码，LOCATION_CALL_SUCC(0)表示成功，LOCATION_CALL_FAIL(-1)或其他非0值表示失败
     */
    int requestLocation(LocationDataCallback callback);
}

