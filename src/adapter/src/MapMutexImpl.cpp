#include "base/MapMutexImpl.h"

#include <chrono>
#include <mutex>

// DataEngine 等模块会在已持锁时调用 update_block_state() 等同锁接口，需可重入。
class MapMutexImpl::Impl {
public:
    std::recursive_timed_mutex mutex;
};

MapMutexImpl::MapMutexImpl(const std::string&, uint8_t) : pImpl(new Impl()) {}
MapMutexImpl::~MapMutexImpl() = default;

bool MapMutexImpl::take(int timeout) {
    if (timeout < 0) {
        pImpl->mutex.lock();
        return true;
    }
    return pImpl->mutex.try_lock_for(std::chrono::seconds(timeout));
}

bool MapMutexImpl::try_take() { return pImpl->mutex.try_lock(); }

bool MapMutexImpl::release() {
    pImpl->mutex.unlock();
    return true;
}
