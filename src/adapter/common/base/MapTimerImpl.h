#pragma once
#include "TimerCommonInterface.h"
#include <string>
#include <functional>
#include <memory>

/*
 * 平台实现约束（红绿灯、巡航依赖）：
 *   1. callback 投递到 SDK 主线程执行，与 BNetwork_fetch、定位 / 罗盘回调同一线程串行；
 *   2. stop() 返回或对象析构后不得再触发 callback，包括已排队未执行的。
 */
class MapTimerImpl : public TimerCommonInterface {
public:
    MapTimerImpl(const std::string &name, std::function<void(void*)> callback, void *ctx,
                  uint32_t timeout, bool isPeriodic, bool isSoftTimer);
    ~MapTimerImpl();

    bool start() override;
    bool stop() override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};
