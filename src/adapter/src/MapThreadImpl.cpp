#include "base/MapThreadImpl.h"

#include <chrono>
#include <functional>
#include <thread>

#ifndef _WIN32
#include <pthread.h>
#endif

class MapThreadImpl::Impl {
public:
    std::string name;
    std::function<void(void*)> func;
    void* arg{nullptr};
    std::thread worker;
    bool running{false};
};

MapThreadImpl::MapThreadImpl(const std::string& name, std::function<void(void*)> func, void* arg, uint32_t, int8_t)
    : pImpl(new Impl()) {
    pImpl->name = name;
    pImpl->func = std::move(func);
    pImpl->arg = arg;
}

MapThreadImpl::~MapThreadImpl() { stop(); }

bool MapThreadImpl::start() {
    if (pImpl->running) {
        return false;
    }
    pImpl->running = true;
    pImpl->worker = std::thread([this]() { pImpl->func(pImpl->arg); });
    return true;
}

bool MapThreadImpl::stop() {
    if (!pImpl->running) {
        return true;
    }
    if (pImpl->worker.joinable()) {
        pImpl->worker.detach();
    }
    pImpl->running = false;
    return true;
}

bool MapThreadImpl::resume() { return true; }

bool MapThreadImpl::detach() {
    if (pImpl->worker.joinable()) {
        pImpl->worker.detach();
    }
    return true;
}

bool MapThreadImpl::exit() {
#ifdef _WIN32
    // Windows 无 pthread_exit，线程函数返回即结束
    return true;
#else
    pthread_exit(nullptr);
    return true;
#endif
}

void MapThreadImpl::delay(uint32_t ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
void MapThreadImpl::yield() { std::this_thread::yield(); }
uint64_t MapThreadImpl::id() { return static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id())); }
