#pragma once
#include <cstdint>

/**
 * @brief 时钟通用接口抽象类
 *
 * 提供毫秒级时间获取能力，各平台需实现该接口。
 */
class ClockCommonInterface {
public:
    /**
     * @brief 获取当前毫秒时间戳
     *
     * @return 毫秒单位的时间戳
     */
    virtual uint64_t getMillisecond() = 0;

    virtual ~ClockCommonInterface() = default;
};
