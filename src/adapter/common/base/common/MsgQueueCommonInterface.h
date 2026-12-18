#pragma once
#include <string>
#include <cstdint>

/**
 * @brief 消息队列通用接口抽象类
 * 
 * 定义了消息队列操作的标准接口，各平台需要实现此接口来提供具体的消息队列功能。
 * 消息队列用于线程间的数据传输，支持异步通信和优先级消息。
 */
class MsgQueueCommonInterface {
public:
    /**
     * @brief 虚析构函数
     */
    virtual ~MsgQueueCommonInterface() = default;
    
    /**
     * @brief 发送消息
     * 
     * 向消息队列发送一条消息。如果队列已满，则丢弃消息并返回false。
     * 
     * @param buffer 要发送的消息数据指针
     * @param size 消息数据大小，单位字节
     * @return true 发送成功，false 发送失败（队列已满）
     */
    virtual bool send(const void* buffer, uint32_t size) = 0;
    
    /**
     * @brief 等待发送消息
     * 
     * 向消息队列发送一条消息。如果队列已满，则等待直到超时。
     * 
     * @param buffer 要发送的消息数据指针
     * @param size 消息数据大小，单位字节
     * @param timeout 等待超时时间，单位秒。默认值为1秒。
     *                0表示立即返回，负数表示无限等待。
     * @return true 发送成功，false 发送失败或超时
     */
    virtual bool send_wait(const void* buffer, uint32_t size, int timeout = 1) = 0;
    
    /**
     * @brief 发送紧急消息
     * 
     * 向消息队列发送一条紧急消息。紧急消息会被插入到队列头部，
     * 优先于普通消息被接收。
     * 
     * @param buffer 要发送的消息数据指针
     * @param size 消息数据大小，单位字节
     * @return true 发送成功，false 发送失败
     */
    virtual bool urgent(const void* buffer, uint32_t size) = 0;
    
    /**
     * @brief 接收消息
     * 
     * 从消息队列接收一条消息。如果队列为空，则等待直到超时。
     * 
     * @param buffer 用于存储接收到的消息数据的缓冲区指针
     * @param size 缓冲区大小，单位字节
     * @param timeout 等待超时时间，单位秒。默认值为1秒。
     *                0表示立即返回，负数表示无限等待。
     * @return true 接收成功，false 接收失败或超时
     */
    virtual bool recv(void* buffer, uint32_t size, int timeout = 1) = 0;
    
    /**
     * @brief 获取消息数量
     * 
     * 获取当前消息队列中的消息数量。
     * 
     * @return 队列中的消息数量
     */
    virtual int count() const = 0;
}; 