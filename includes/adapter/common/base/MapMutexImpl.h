#pragma once
#include "MutexCommonInterface.h"
#include <string>
#include <memory>

class MapMutexImpl : public MutexCommonInterface {
public:
    MapMutexImpl(const std::string &name, uint8_t flag = 1);
    ~MapMutexImpl();

    bool take(int timeout = 1) override;
    bool try_take() override;
    bool release() override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};
