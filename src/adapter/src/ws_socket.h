#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>

namespace sim_ws::net {

// 保留 Winsock SOCKET 的完整宽度，同时隔离系统头文件。
using Socket = std::uintptr_t;
constexpr Socket kInvalidSocket = static_cast<Socket>(-1);

struct WakePair {
    Socket reader = kInvalidSocket;
    Socket writer = kInvalidSocket;
};

constexpr int kPollIn = 1;
constexpr int kPollOut = 2;
constexpr int kPollErr = 4;
constexpr int kPollHup = 8;
constexpr int kRetry = -2; // 非阻塞收发暂不可用或被中断

inline std::int64_t NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

inline int Remaining(std::int64_t deadline) {
    const std::int64_t left = deadline - NowMs();
    return left > 0 ? static_cast<int>(left) : 0;
}

bool CreateWakePair(WakePair& wake);
void CloseWakePair(const WakePair& wake);
void Wake(const WakePair& wake);
void CloseSocket(Socket socket);

// 同时等待网络和唤醒事件。超时或仅被唤醒时返回 0，出错返回 -1。
int Poll(const WakePair& wake, Socket socket, int events, int timeoutMs);

// 返回收发的字节数（Receive 返回 0 表示对端关闭）、kRetry 或 -1。
int Send(Socket socket, const char* data, int size);
int Receive(Socket socket, char* data, int size);

Socket ConnectTcp(const char* host, const char* port, const WakePair& wake,
                  const std::atomic<bool>& stopRequested, std::int64_t deadline);

} // namespace sim_ws::net
