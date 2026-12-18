#include "base/MapTimerImpl.h"

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include "freertos_app.h"

// 线程约定：回调投递到 SDK 主线程执行；stop() 或析构之后不再触发回调，包括已经投递、尚未执行的那一次。
// 工作线程和已投递的任务只持有 Shared，不访问 MapTimerImpl 本身，所以 stop() 可以 detach 而不必 join。
class MapTimerImpl::Impl {
public:
    struct Shared {
        std::function<void(void*)> callback;
        void* ctx{nullptr};
        uint32_t timeoutMs{0};
        bool periodic{false};
        std::atomic<uint64_t> generation{0};   // start / stop 时递增，作废旧线程与旧任务
        std::atomic<bool> running{false};
    };

    std::shared_ptr<Shared> shared{std::make_shared<Shared>()};
};

MapTimerImpl::MapTimerImpl(const std::string&, std::function<void(void*)> callback, void* ctx,
                           uint32_t timeout, bool isPeriodic, bool)
    : pImpl(new Impl()) {
    pImpl->shared->callback = std::move(callback);
    pImpl->shared->ctx = ctx;
    pImpl->shared->timeoutMs = timeout;
    pImpl->shared->periodic = isPeriodic;
}

MapTimerImpl::~MapTimerImpl() { stop(); }

bool MapTimerImpl::start() {
    std::shared_ptr<Impl::Shared> shared = pImpl->shared;
    if (shared->running.exchange(true)) {
        return false;
    }
    const uint64_t generation = ++shared->generation;
    std::thread([shared, generation]() {
        do {
            std::this_thread::sleep_for(std::chrono::milliseconds(shared->timeoutMs));
            if (shared->generation.load() != generation) {
                return;
            }
            EnqueueMainThreadMapWork([shared, generation]() {
                if (shared->generation.load() != generation) {
                    return;
                }
                if (!shared->periodic) {
                    shared->running.store(false);
                }
                if (shared->callback) {
                    shared->callback(shared->ctx);
                }
            });
        } while (shared->periodic);
    }).detach();
    return true;
}

bool MapTimerImpl::stop() {
    if (pImpl->shared->running.exchange(false)) {
        ++pImpl->shared->generation;
    }
    return true;
}
