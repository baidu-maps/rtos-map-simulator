#pragma once
#include <string>
#include <cstdint>

/**
 * @brief 事件通用接口抽象类
 * 
 * 定义了事件操作的标准接口，各平台需要实现此接口来提供具体的事件功能。
 * 事件用于线程间的同步通信，一个线程可以发送事件，其他线程可以等待接收事件。
 */
class EventCommonInterface {
public:
    /**
     * @brief 虚析构函数
     */
    virtual ~EventCommonInterface() = default;
    
    /**
     * @brief 发送事件
     * 
     * 向事件对象发送指定的事件标志位。这会唤醒等待该事件的线程。
     * 
     * @param set 要发送的事件标志位，可以是多个标志位的组合
     * @return true 发送成功，false 发送失败
     */
    virtual bool send(uint32_t set) = 0;
    
    /**
     * @brief 接收事件
     * 
     * 等待接收指定的事件标志位。如果事件未到达，则等待直到超时。
     * 
     * @param set 要等待的事件标志位，可以是多个标志位的组合
     * @param opt 接收选项：
     *            - 0: 等待所有指定的标志位都设置
     *            - 1: 等待任意一个指定的标志位设置
     *            - 2: 清除已接收的标志位
     * @param timeout 等待超时时间，单位秒。负数表示无限等待。
     * @param recved 输出参数，用于返回实际接收到的事件标志位。可以为nullptr。
     * @return true 成功接收到事件，false 接收失败或超时
     */
    virtual bool recv(uint32_t set, uint8_t opt, int timeout, uint32_t* recved = nullptr) = 0;
}; 