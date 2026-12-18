#include "base/MapSemaphoreImpl.h"

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>

class MapSemaphoreImpl::Impl {
public:
    std::mutex mtx;
    std::condition_variable cv;
    int count{0};
};

MapSemaphoreImpl::MapSemaphoreImpl(const std::string&, uint32_t value) : pImpl(new Impl()) {
    pImpl->count = static_cast<int>(value);
}

MapSemaphoreImpl::MapSemaphoreImpl(const std::string&, uint32_t value, uint8_t) : pImpl(new Impl()) {
    pImpl->count = static_cast<int>(value);
}

MapSemaphoreImpl::~MapSemaphoreImpl() = default;

bool MapSemaphoreImpl::take(int timeout) {
    std::unique_lock<std::mutex> lock(pImpl->mtx);
    if (timeout < 0) {
        pImpl->cv.wait(lock, [this]() { return pImpl->count > 0; });
    } else if (!pImpl->cv.wait_for(lock, std::chrono::seconds(timeout), [this]() { return pImpl->count > 0; })) {
        return false;
    }
    --pImpl->count;
    return true;
}

bool MapSemaphoreImpl::try_take() {
    std::lock_guard<std::mutex> lock(pImpl->mtx);
    if (pImpl->count <= 0) {
        return false;
    }
    --pImpl->count;
    return true;
}

bool MapSemaphoreImpl::release() {
    std::lock_guard<std::mutex> lock(pImpl->mtx);
    ++pImpl->count;
    pImpl->cv.notify_one();
    return true;
}
