#pragma once
#include "SemaphoreCommonInterface.h"
#include <string>
#include <memory>

class MapSemaphoreImpl : public SemaphoreCommonInterface {
public:
    MapSemaphoreImpl(const std::string &name, uint32_t value);
    MapSemaphoreImpl(const std::string &name, uint32_t value, uint8_t flag);
    ~MapSemaphoreImpl();

    bool take(int timeout = 1) override;
    bool try_take() override;
    bool release() override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};
