#pragma once
#include <string>
#include <vector>
#include <functional>
#include <cstdint>
// #include "device/v_device_info.h"

/**
 * @brief 设备平台工具函数返回值定义
 */
#define DEVICE_CALL_SUCC  0   // 设备调用成功
#define DEVICE_CALL_FAIL  -1  // 设备调用失败

#ifdef HUAWEI_PLATFORM
extern "C" void OH_GetDeviceID(uint8_t *deviceID, uint32_t *deviceIdLen);
#endif

/**
 * @brief 设备平台工具命名空间
 *
 * 定义了设备信息相关的平台工具函数，各平台需要实现这些函数来提供具体的设备信息功能。
 * 这些函数是平台特定的，不同平台可以有不同的实现。
 */
namespace device_platform_util {
    /**
     * 设备信息结构体 - 对应快应用 device.getInfo 返回值
     */
    struct CVDeviceInfo
    {
        std::string brand;                    // 设备品牌
        std::string manufacturer;             // 设备生产商
        std::string model;                    // 设备型号
        std::string product;                  // 设备代号
        std::string osType;                   // 操作系统名称
        std::string osVersionName;            // 操作系统版本名称
        int osVersionCode;                   // 操作系统版本号
        std::string platformVersionName;      // 运行平台版本名称
        int platformVersionCode;             // 运行平台版本号
        std::string language;                 // 系统语言
        std::string region;                   // 系统地区
        int screenWidth;                    // 屏幕宽
        int screenHeight;                   // 屏幕高
        int windowWidth;                    // 可使用窗口宽度
        int windowHeight;                   // 可使用窗口高度
        int statusBarHeight;                 // 状态栏高度
        float screenDensity;                 // 设备的屏幕密度
        std::string vendorOsName;             // 手机厂商系统的名称
        std::string vendorOsVersion;          // 手机厂商系统的版本号
        std::string deviceType;               // 设备类型，如 'watch', 'phone', 'tablet' 等
        float screenRefreshRate;             // 屏幕显示刷新率
        std::string deviceName;               // 设备名称
        std::string hardwareVersion;          // 硬件版本
        std::string softwareVersion;          // 软件版本
    };
    /**
     * @brief 获取设备信息
     *
     * @param deviceInfo 输出参数，设备信息结构体
     * @return int 返回状态码，DEVICE_CALL_SUCC(0)表示成功，DEVICE_CALL_FAIL(-1)或其他非0值表示失败
     */
    int getDeviceInfo(CVDeviceInfo& deviceInfo);

    /**
     * @brief 获取设备唯一标识
     *
     * @param deviceId 输出参数，设备 ID 字符串
     * @return int DEVICE_CALL_SUCC(0) 成功；DEVICE_CALL_FAIL(-1) 失败
     */
    int getDeviceId(std::string& deviceId);

    /**
     * @brief 获取用户唯一标识
     *
     * @param userId 输出参数，用户 ID 字符串
     */
    int getUserId(std::string& userId);

    /**
     * @brief 获取广告唯一标识
     *
     * @param advertisingId 输出参数，广告 ID 字符串
     */
    int getAdvertisingId(std::string& advertisingId);

    /**
     * @brief 获取设备序列号
     *
     * @param serial 输出参数，序列号字符串
     */
    int getSerial(std::string& serial);

    /**
     * @brief 获取设备MAC地址
     *
     * @param mac 输出参数，MAC 地址字符串
     */
    int getMac(std::string& mac);

    /**
     * @brief 获取设备ICCID
     *
     * @param iccid 输出参数，ICCID 字符串
     */
    int getDeviceICCID(std::string& iccid);

    /**
     * @brief 获取存储空间总大小
     *
     * @param totalStorage 输出参数，存储空间总大小（字节）
     * @return int 返回状态码，DEVICE_CALL_SUCC(0)表示成功，DEVICE_CALL_FAIL(-1)或其他非0值表示失败
     */
    int getTotalStorage(int* totalStorage);

    /**
     * @brief 获取存储空间可用大小
     *
     * @param availableStorage 输出参数，存储空间可用大小（字节）
     * @return int 返回状态码，DEVICE_CALL_SUCC(0)表示成功，DEVICE_CALL_FAIL(-1)或其他非0值表示失败
     */
    int getAvailableStorage(int* availableStorage);

    /**
     * @brief 获取CPU信息
     *
     * @param cpuInfo 输出参数，CPU 信息字符串
     */
    int getCpuInfo(std::string& cpuInfo);
}
