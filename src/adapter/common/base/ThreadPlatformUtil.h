#pragma once
#include <cstdint>

/**
 * @brief 线程平台工具命名空间
 * 
 * 定义了线程相关的静态工具函数，各平台需要实现这些函数来提供具体的线程工具功能。
 * 这些函数是静态的，可以直接调用，无需创建对象实例。
 */
namespace thread_platform_util {
    /**
     * @brief 线程延时
     * 
     * 让当前线程休眠指定的毫秒数。这是一个静态函数，可以直接调用。
     * 
     * @param ms 延时时间，单位毫秒
     */
    void delay(uint32_t ms);
    
    /**
     * @brief 线程让出
     * 
     * 让出CPU时间片，允许其他线程执行。这是一个静态函数，可以直接调用。
     * 线程让出后可能会立即重新获得执行权。
     */
    void yield();
}