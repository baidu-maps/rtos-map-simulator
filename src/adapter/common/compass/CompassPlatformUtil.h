#pragma once
#include <functional>
#include <cstdint>

/**
 * @brief 指南针平台工具函数返回值定义
 */
#define COMPASS_CALL_SUCC  0   // 指南针调用成功
#define COMPASS_CALL_FAIL  -1  // 指南针调用失败

/**
 * @brief 指南针平台工具命名空间
 * 
 * 定义了指南针相关的平台工具函数，各平台需要实现这些函数来提供具体的指南针功能。
 * 这些函数是平台特定的，不同平台可以有不同的实现。
 */
namespace compass_platform_util {
    /**
     * @brief 指南针数据回调函数类型
     */
    typedef std::function<void(double direction, int accuracy)> CompassDataCallback;
    /**
     * @brief 订阅指南针数据
     * 
     * @param callback 指南针数据回调函数
     * @param userData 用户数据指针
     * @return int 返回状态码，COMPASS_CALL_SUCC(0)表示成功，COMPASS_CALL_FAIL(-1)或其他非0值表示失败
     */
    int subscribeCompass(CompassDataCallback callback, void* userData);
    
    /**
     * @brief 取消订阅指南针数据
     * 
     * @param callback 指南针数据回调函数（用于匹配订阅）
     * @return int 返回状态码，COMPASS_CALL_SUCC(0)表示成功，COMPASS_CALL_FAIL(-1)或其他非0值表示失败
     */
    int unsubscribeCompass(CompassDataCallback callback);
    
    /**
     * @brief 单次请求指南针数据
     * 
     * @param callback 指南针数据回调函数（单次调用后自动清理）
     * @return int 返回状态码，COMPASS_CALL_SUCC(0)表示成功，COMPASS_CALL_FAIL(-1)或其他非0值表示失败
     */
    int requestCompass(CompassDataCallback callback);
}

