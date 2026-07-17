#pragma once
#include "EventCommonInterface.h"
#include <string>
#include <memory>

class MapEventImpl final : public EventCommonInterface {
public:
    MapEventImpl(const std::string &name, uint8_t flag);
    ~MapEventImpl();

    bool send(uint32_t set) override;
    bool recv(uint32_t set, uint8_t opt, int timeout, uint32_t* recved = nullptr) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};
