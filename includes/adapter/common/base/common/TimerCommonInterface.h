#pragma once
#include <string>
#include <cstdint>
#include <functional>

/**
 * @brief 定时器通用接口抽象类
 * 
 * 定义了定时器操作的标准接口，各平台需要实现此接口来提供具体的定时器功能。
 * 定时器用于在指定时间后执行回调函数，支持一次性定时和周期性定时。
 */
class TimerCommonInterface {
public:
    /**
     * @brief 虚析构函数
     */
    virtual ~TimerCommonInterface() = default;
    
    /**
     * @brief 启动定时器
     * 
     * 启动定时器，开始计时。定时器启动后会在指定时间间隔后执行回调函数。
     * 如果定时器已经启动，则返回false。
     * 
     * @return true 启动成功，false 启动失败或定时器已启动
     */
    virtual bool start() = 0;
    
    /**
     * @brief 停止定时器
     * 
     * 停止定时器，取消定时任务。停止后需要重新启动才能继续工作。
     * 
     * @return true 停止成功，false 停止失败
     */
    virtual bool stop() = 0;
}; 