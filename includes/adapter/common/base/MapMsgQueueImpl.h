#pragma once
#include "MsgQueueCommonInterface.h"
#include <string>
#include <memory>

class MapMsgQueueImpl : public MsgQueueCommonInterface {
public:
    MapMsgQueueImpl(const std::string &name, uint32_t msg_size, uint32_t max_msgs, uint8_t flag);
    ~MapMsgQueueImpl();

    bool send(const void* buffer, uint32_t size) override;
    bool send_wait(const void* buffer, uint32_t size, int timeout = 1) override;
    bool urgent(const void* buffer, uint32_t size) override;
    bool recv(void* buffer, uint32_t size, int timeout = 1) override;
    int count() const override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};
