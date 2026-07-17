#include "MapTimerImpl.h"

#include <atomic>
#include <chrono>
#include <thread>

class MapTimerImpl::Impl {
public:
    std::function<void(void*)> callback;
    void* ctx{nullptr};
    uint32_t timeoutMs{0};
    bool periodic{false};
    std::atomic<bool> running{false};
    std::thread worker;
};

MapTimerImpl::MapTimerImpl(const std::string&, std::function<void(void*)> callback, void* ctx,
                           uint32_t timeout, bool isPeriodic, bool)
    : pImpl(new Impl()) {
    pImpl->callback = std::move(callback);
    pImpl->ctx = ctx;
    pImpl->timeoutMs = timeout;
    pImpl->periodic = isPeriodic;
}

MapTimerImpl::~MapTimerImpl() { stop(); }

bool MapTimerImpl::start() {
    if (pImpl->running.exchange(true)) {
        return false;
    }
    pImpl->worker = std::thread([this]() {
        do {
            std::this_thread::sleep_for(std::chrono::milliseconds(pImpl->timeoutMs));
            if (!pImpl->running.load()) {
                break;
            }
            if (pImpl->callback) {
                pImpl->callback(pImpl->ctx);
            }
        } while (pImpl->periodic && pImpl->running.load());
        pImpl->running.store(false);
    });
    return true;
}

bool MapTimerImpl::stop() {
    if (!pImpl->running.exchange(false)) {
        return true;
    }
    if (pImpl->worker.joinable()) {
        pImpl->worker.detach();
    }
    return true;
}
