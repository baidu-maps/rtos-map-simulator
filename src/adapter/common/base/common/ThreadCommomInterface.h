#pragma once
#include <string>
#include <functional>
#include <cstdint>

/**
 * @brief 线程通用接口抽象类
 * 
 * 定义了线程操作的标准接口，各平台需要实现此接口来提供具体的线程功能。
 * 该接口提供了线程的创建、控制、状态查询等基本操作。
 */
class ThreadCommomInterface {
public:
    /**
     * @brief 虚析构函数
     */
    virtual ~ThreadCommomInterface() = default;
    
    /**
     * @brief 启动线程
     * 
     * 开始执行线程函数。如果线程已经启动，则返回false。
     * 
     * @return true 启动成功，false 启动失败或线程已启动
     */
    virtual bool start() = 0;
    
    /**
     * @brief 停止线程
     * 
     * 强制停止线程执行。线程停止后需要重新启动才能继续执行。
     * 
     * @return true 停止成功，false 停止失败
     */
    virtual bool stop() = 0;
    
    /**
     * @brief 恢复线程
     * 
     * 恢复被暂停的线程执行。只有被暂停的线程才能恢复。
     * 
     * @return true 恢复成功，false 恢复失败或线程未被暂停
     */
    virtual bool resume() = 0;
    
    /**
     * @brief 分离线程
     * 
     * 将线程设置为分离状态，线程结束后自动释放资源。
     * 分离后的线程无法被join等待。
     * 
     * @return true 分离成功，false 分离失败
     */
    virtual bool detach() = 0;
    
    /**
     * @brief 退出线程
     * 
     * 让当前线程退出执行。通常在线程函数内部调用。
     * 
     * @return true 退出成功，false 退出失败
     */
    virtual bool exit() = 0;
    
    /**
     * @brief 线程延时
     * 
     * 让当前线程休眠指定的毫秒数。
     * 
     * @param ms 延时时间，单位毫秒
     */
    virtual void delay(uint32_t ms) = 0;
    
    /**
     * @brief 线程让出
     * 
     * 让出CPU时间片，允许其他线程执行。
     * 线程让出后可能会立即重新获得执行权。
     */
    virtual void yield() = 0;
    
    /**
     * @brief 获取线程ID
     * 
     * 获取当前线程的唯一标识符。
     * 
     * @return 线程ID，64位无符号整数
     */
    virtual uint64_t id() = 0;
}; 