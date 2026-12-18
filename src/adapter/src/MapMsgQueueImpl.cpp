#include "base/MapMsgQueueImpl.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>

class MapMsgQueueImpl::Impl {
public:
    uint32_t msgSize{0};
    uint32_t maxMsgs{0};
    std::deque<std::vector<uint8_t>> queue;
    mutable std::mutex mtx;
    std::condition_variable cv;
};

MapMsgQueueImpl::MapMsgQueueImpl(const std::string&, uint32_t msg_size, uint32_t max_msgs, uint8_t) : pImpl(new Impl()) {
    pImpl->msgSize = msg_size;
    pImpl->maxMsgs = max_msgs;
}

MapMsgQueueImpl::~MapMsgQueueImpl() = default;

bool MapMsgQueueImpl::send(const void* buffer, uint32_t size) {
    std::lock_guard<std::mutex> lock(pImpl->mtx);
    if (pImpl->queue.size() >= pImpl->maxMsgs) {
        return false;
    }
    pImpl->queue.emplace_back(static_cast<const uint8_t*>(buffer), static_cast<const uint8_t*>(buffer) + size);
    pImpl->cv.notify_one();
    return true;
}

bool MapMsgQueueImpl::send_wait(const void* buffer, uint32_t size, int timeout) {
    std::unique_lock<std::mutex> lock(pImpl->mtx);
    auto not_full = [this]() { return pImpl->queue.size() < pImpl->maxMsgs; };
    if (timeout < 0) {
        // 负数 = 无限阻塞等待（与 MsgQueueCommonInterface 契约、华为实现一致）
        pImpl->cv.wait(lock, not_full);
    } else if (timeout == 0) {
        // 0 = 立即返回
        if (!not_full()) {
            return false;
        }
    } else {
        // 正数 = 毫秒级限时等待
        if (!pImpl->cv.wait_for(lock, std::chrono::milliseconds(timeout), not_full)) {
            return false;
        }
    }
    pImpl->queue.emplace_back(static_cast<const uint8_t*>(buffer), static_cast<const uint8_t*>(buffer) + size);
    pImpl->cv.notify_one();
    return true;
}

bool MapMsgQueueImpl::urgent(const void* buffer, uint32_t size) {
    std::lock_guard<std::mutex> lock(pImpl->mtx);
    if (pImpl->queue.size() >= pImpl->maxMsgs) {
        return false;
    }
    pImpl->queue.emplace_front(static_cast<const uint8_t*>(buffer), static_cast<const uint8_t*>(buffer) + size);
    pImpl->cv.notify_one();
    return true;
}

bool MapMsgQueueImpl::recv(void* buffer, uint32_t size, int timeout) {
    std::unique_lock<std::mutex> lock(pImpl->mtx);
    auto not_empty = [this]() { return !pImpl->queue.empty(); };
    if (timeout < 0) {
        // 负数 = 无限阻塞等待：DataLoop 靠它避免空转（见 req_queue.cpp pop_front 传 -1）
        pImpl->cv.wait(lock, not_empty);
    } else if (timeout == 0) {
        // 0 = 立即返回（try_pop_front 的非阻塞轮询）
        if (!not_empty()) {
            return false;
        }
    } else {
        // 正数 = 毫秒级限时等待
        if (!pImpl->cv.wait_for(lock, std::chrono::milliseconds(timeout), not_empty)) {
            return false;
        }
    }
    auto msg = std::move(pImpl->queue.front());
    pImpl->queue.pop_front();
    std::memcpy(buffer, msg.data(), std::min<size_t>(size, msg.size()));
    pImpl->cv.notify_one();
    return true;
}

int MapMsgQueueImpl::count() const {
    std::lock_guard<std::mutex> lock(pImpl->mtx);
    return static_cast<int>(pImpl->queue.size());
}
