#pragma once
#include <string>
#include <cstdint>

/**
 * @brief 互斥锁通用接口抽象类
 * 
 * 定义了互斥锁操作的标准接口，各平台需要实现此接口来提供具体的互斥锁功能。
 * 互斥锁用于保护共享资源，确保同一时刻只有一个线程可以访问被保护的资源。
 */
class MutexCommonInterface {
public:
    /**
     * @brief 虚析构函数
     */
    virtual ~MutexCommonInterface() = default;
    
    /**
     * @brief 获取互斥锁
     * 
     * 尝试获取互斥锁的所有权。如果锁已被其他线程持有，则等待直到超时。
     * 
     * @param timeout 等待超时时间，单位秒。默认值为1秒。
     *                0表示立即返回，负数表示无限等待。
     * @return true 成功获取锁，false 获取失败或超时
     */
    virtual bool take(int timeout = 1) = 0;
    
    /**
     * @brief 尝试获取互斥锁
     * 
     * 尝试获取互斥锁的所有权，不等待。如果锁已被其他线程持有，立即返回false。
     * 
     * @return true 成功获取锁，false 锁已被其他线程持有
     */
    virtual bool try_take() = 0;
    
    /**
     * @brief 释放互斥锁
     * 
     * 释放当前线程持有的互斥锁，允许其他线程获取锁。
     * 只有持有锁的线程才能释放锁。
     * 
     * @return true 释放成功，false 释放失败（如当前线程未持有锁）
     */
    virtual bool release() = 0;
}; 