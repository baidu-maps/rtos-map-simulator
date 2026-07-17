#pragma once
#include <string>
#include <cstdint>

/**
 * @brief 信号量通用接口抽象类
 * 
 * 定义了信号量操作的标准接口，各平台需要实现此接口来提供具体的信号量功能。
 * 信号量用于控制对有限资源的访问，允许多个线程同时访问资源，但限制访问数量。
 */
class SemaphoreCommonInterface {
public:
    /**
     * @brief 虚析构函数
     */
    virtual ~SemaphoreCommonInterface() = default;
    
    /**
     * @brief 获取信号量
     * 
     * 尝试获取一个信号量计数。如果信号量计数为0，则等待直到超时。
     * 成功获取后，信号量计数减1。
     * 
     * @param timeout 等待超时时间，单位秒。默认值为1秒。
     *                0表示立即返回，负数表示无限等待。
     * @return true 成功获取信号量，false 获取失败或超时
     */
    virtual bool take(int timeout = 1) = 0;
    
    /**
     * @brief 尝试获取信号量
     * 
     * 尝试获取一个信号量计数，不等待。如果信号量计数为0，立即返回false。
     * 成功获取后，信号量计数减1。
     * 
     * @return true 成功获取信号量，false 信号量计数为0
     */
    virtual bool try_take() = 0;
    
    /**
     * @brief 释放信号量
     * 
     * 释放一个信号量计数，使信号量计数加1。
     * 这会唤醒等待获取信号量的线程。
     * 
     * @return true 释放成功，false 释放失败
     */
    virtual bool release() = 0;
}; 