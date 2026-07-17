#pragma once
#include "ThreadCommomInterface.h"
#include <string>
#include <functional>
#include <cstdint>
#include <memory>

class MapThreadImpl : public ThreadCommomInterface {
public:
    MapThreadImpl(const std::string &name, std::function<void(void*)> func, void* arg, uint32_t stack_size, int8_t priority);
    ~MapThreadImpl();
    bool start() override;
    bool stop() override;
    bool resume() override;
    bool detach() override;
    bool exit() override;
    void delay(uint32_t ms) override;
    void yield() override;
    uint64_t id() override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};