#pragma once
#include "TimerCommonInterface.h"
#include <string>
#include <functional>
#include <memory>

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
