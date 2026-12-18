#include "base/MapEventImpl.h"

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>

class MapEventImpl::Impl {
public:
    std::mutex mtx;
    std::condition_variable cv;
    uint32_t flags{0};
};

MapEventImpl::MapEventImpl(const std::string&, uint8_t) : pImpl(new Impl()) {}
MapEventImpl::~MapEventImpl() = default;

bool MapEventImpl::send(uint32_t set) {
    std::lock_guard<std::mutex> lock(pImpl->mtx);
    pImpl->flags |= set;
    pImpl->cv.notify_all();
    return true;
}

bool MapEventImpl::recv(uint32_t set, uint8_t opt, int timeout, uint32_t* recved) {
    auto ready = [this, set, opt]() {
        return (opt == 1) ? ((pImpl->flags & set) != 0) : ((pImpl->flags & set) == set);
    };
    std::unique_lock<std::mutex> lock(pImpl->mtx);
    bool ok = false;
    if (timeout < 0) {
        pImpl->cv.wait(lock, ready);
        ok = true;
    } else {
        ok = pImpl->cv.wait_for(lock, std::chrono::seconds(timeout), ready);
    }
    if (!ok) {
        return false;
    }
    uint32_t got = pImpl->flags & set;
    if (recved) {
        *recved = got;
    }
    if (opt == 2) {
        pImpl->flags &= ~got;
    }
    return true;
}
