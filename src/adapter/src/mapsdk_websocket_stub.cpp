// 模拟器 WebSocket 平台适配（network_websocket.h）：两端共用的会话实现，每个 session 一个工作线程，只支持 ws://。
// 回调经 EnqueueMainThreadMapWork 投递到 SDK 主线程；DestroySession 之后已排队的回调全部丢弃。
// 死链检测：已连接后 SIM_WS_PING_INTERVAL_MS 没收到数据就发 ping，SIM_WS_IDLE_TIMEOUT_MS 仍没收到则 ERR_IO。

#ifndef SIM_WS_PING_INTERVAL_MS
#define SIM_WS_PING_INTERVAL_MS 15000
#endif
#ifndef SIM_WS_IDLE_TIMEOUT_MS
#define SIM_WS_IDLE_TIMEOUT_MS 30000
#endif

#include "network_websocket.h"
#include "ws_frame.h"
#include "ws_socket.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <deque>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>

// 定义在 freertos_app.cpp（回环测试中由测试提供）；这里只声明，避免引入地图运行时头文件
void EnqueueMainThreadMapWork(std::function<void()> fn);

namespace {

namespace net = sim_ws::net;

constexpr size_t kMaxMessageBytes = 4 * 1024 * 1024;
constexpr size_t kMaxHandshakeBytes = 16 * 1024;
constexpr int kCloseWaitMs = 3000;
constexpr int kWriteTimeoutMs = 10000;
constexpr int64_t kPingIntervalMs = SIM_WS_PING_INTERVAL_MS;
constexpr int64_t kIdleTimeoutMs = SIM_WS_IDLE_TIMEOUT_MS;

struct WsSession {
    void* handle = nullptr;
    std::atomic<bool> alive{true};            // 主线程读写；false 后不再回调
    std::atomic<bool> stopRequested{false};   // DestroySession 置位，工作线程静默退出
    BNetwork_WebsocketCallbacks callbacks{};
    void* userData = nullptr;
    std::string url;
    std::string header;
    int timeoutMs = 10000;
    bool connectCalled = false;               // 只在主线程访问
    std::thread worker;                       // DestroySession 中 detach，不 join
    net::WakePair wake;                       // 析构时关闭；工作线程持有 shared_ptr，所以用到它时一定有效
    std::mutex mu;
    std::deque<std::string> outQueue;         // mu 保护：待发送的已组帧数据
    bool open = false;                        // mu 保护：握手完成且未终止
    bool closeRequested = false;              // mu 保护

    ~WsSession() {
        net::CloseWakePair(wake);
    }
};

struct Handle {
    std::shared_ptr<WsSession> s;
};

void RandomBytes(uint8_t* out, size_t n) {
    thread_local std::mt19937 rng{std::random_device{}()};
    for (size_t i = 0; i < n; ++i) {
        out[i] = static_cast<uint8_t>(rng() & 0xFF);
    }
}

std::string ClientFrame(uint8_t opcode, const uint8_t* data, size_t len) {
    uint8_t mask[4];
    RandomBytes(mask, sizeof(mask));
    return sim_ws::EncodeFrame(opcode, data, len, mask);
}

bool CloseRequested(WsSession& s) {
    std::lock_guard<std::mutex> lk(s.mu);
    return s.closeRequested;
}

void Post(const std::shared_ptr<WsSession>& s, std::function<void(WsSession&)> fn) {
    EnqueueMainThreadMapWork([s, fn]() {
        if (s->alive.load()) {
            fn(*s);
        }
    });
}

// 恰好一次终止回调；DestroySession 引起的退出不回调
void Finish(const std::shared_ptr<WsSession>& s, bool isError, int code) {
    {
        std::lock_guard<std::mutex> lk(s->mu);
        s->open = false;
    }
    if (s->stopRequested.load()) {
        return;
    }
    std::fprintf(stderr, "[WsStub] %s code=%d\n", isError ? "error" : "closed", code);
    Post(s, [isError, code](WsSession& w) {
        if (isError) {
            if (w.callbacks.error_cb) w.callbacks.error_cb(w.handle, w.userData, code);
        } else if (w.callbacks.closed_cb) {
            w.callbacks.closed_cb(w.handle, w.userData, code);
        }
    });
}

bool WriteAll(WsSession& s, net::Socket fd, const std::string& data) {
    const int64_t deadline = net::NowMs() + kWriteTimeoutMs;
    constexpr size_t kMaxSendBytes = std::numeric_limits<int>::max();
    size_t off = 0;
    while (off < data.size()) {
        const int size = static_cast<int>(std::min(data.size() - off, kMaxSendBytes));
        const int n = net::Send(fd, data.data() + off, size);
        if (n > 0) {
            off += static_cast<size_t>(n);
            continue;
        }
        if (n == net::kRetry) {
            const int waitMs = net::Remaining(deadline);
            if (waitMs == 0 || s.stopRequested.load() || net::Poll(s.wake, fd, net::kPollOut, waitMs) < 0) {
                return false;
            }
            continue;
        }
        return false;
    }
    return true;
}

// 读一次追加到 rx。返回 >0 读到字节数，0 对端关闭，-1 出错，-2 暂无数据
int ReadSome(net::Socket fd, std::string* rx) {
    char buf[16384];
    const int n = net::Receive(fd, buf, sizeof(buf));
    if (n > 0) {
        rx->append(buf, static_cast<size_t>(n));
    }
    return n;
}

// 握手完成返回 true，rx 中保留握手之后的数据；失败时已调用 Finish（或因 Destroy 静默）
bool Handshake(const std::shared_ptr<WsSession>& s, net::Socket fd, const sim_ws::WsUrl& url, int64_t deadline,
               std::string* rx) {
    uint8_t raw[16];
    RandomBytes(raw, sizeof(raw));
    const std::string key = sim_ws::Base64Encode(raw, sizeof(raw));
    if (!WriteAll(*s, fd, sim_ws::BuildHandshakeRequest(url, key, s->header))) {
        Finish(s, true, BNETWORK_WEBSOCKET_ERR_CONNECT);
        return false;
    }
    size_t headerEnd = 0;
    while (true) {
        if (s->stopRequested.load()) return false;
        if (CloseRequested(*s)) {
            Finish(s, false, 1000);
            return false;
        }
        sim_ws::HandshakeStatus hs = sim_ws::CheckHandshakeResponse(*rx, key, &headerEnd);
        if (hs == sim_ws::HandshakeStatus::OK) break;
        if (hs == sim_ws::HandshakeStatus::FAIL || rx->size() > kMaxHandshakeBytes) {
            std::fprintf(stderr, "[WsStub] handshake rejected: %.80s\n", rx->c_str());
            Finish(s, true, BNETWORK_WEBSOCKET_ERR_HANDSHAKE);
            return false;
        }
        if (net::Remaining(deadline) == 0) {
            Finish(s, true, BNETWORK_WEBSOCKET_ERR_CONNECT);
            return false;
        }
        int ev = net::Poll(s->wake, fd, net::kPollIn, net::Remaining(deadline));
        if (ev < 0) {
            Finish(s, true, BNETWORK_WEBSOCKET_ERR_CONNECT);
            return false;
        }
        if (ev & (net::kPollIn | net::kPollHup | net::kPollErr)) {
            int n = ReadSome(fd, rx);
            if (n == 0 || n == -1) {
                Finish(s, true, sim_ws::CheckHandshakeResponse(*rx, key, &headerEnd) == sim_ws::HandshakeStatus::FAIL
                                    ? BNETWORK_WEBSOCKET_ERR_HANDSHAKE
                                    : BNETWORK_WEBSOCKET_ERR_CONNECT);
                return false;
            }
        }
    }
    rx->erase(0, headerEnd);
    return true;
}

// 已连接后的收发循环，退出前调用一次 Finish（Destroy 除外）
void RunOpen(const std::shared_ptr<WsSession>& s, net::Socket fd, std::string rx) {
    sim_ws::MessageAssembler assembler(kMaxMessageBytes);
    bool closeSent = false;
    int64_t closeDeadline = 0;
    bool pendingData = !rx.empty();      // 握手响应后面可能已经带了帧
    int64_t lastRxMs = net::NowMs();     // 最近一次收到字节（握手响应算一次）
    int64_t lastPingMs = 0;
    while (true) {
        if (s->stopRequested.load()) return;
        if (!closeSent) {                // 关闭握手期间只看 closeDeadline
            const int64_t now = net::NowMs();
            if (now - lastRxMs >= kIdleTimeoutMs) {
                std::fprintf(stderr, "[WsStub] idle timeout %lld ms\n", static_cast<long long>(now - lastRxMs));
                Finish(s, true, BNETWORK_WEBSOCKET_ERR_IO);
                return;
            }
            if (now - std::max(lastRxMs, lastPingMs) >= kPingIntervalMs) {
                if (!WriteAll(*s, fd, ClientFrame(sim_ws::kOpPing, nullptr, 0))) {
                    Finish(s, true, BNETWORK_WEBSOCKET_ERR_IO);
                    return;
                }
                lastPingMs = now;
            }
        }
        std::deque<std::string> out;
        bool wantClose = false;
        {
            std::lock_guard<std::mutex> lk(s->mu);
            out.swap(s->outQueue);
            wantClose = s->closeRequested;
        }
        for (const auto& frame : out) {
            if (!WriteAll(*s, fd, frame)) {
                Finish(s, true, BNETWORK_WEBSOCKET_ERR_IO);
                return;
            }
        }
        if (wantClose && !closeSent) {
            const uint8_t code[2] = {0x03, 0xE8};    // 1000
            if (!WriteAll(*s, fd, ClientFrame(sim_ws::kOpClose, code, sizeof(code)))) {
                Finish(s, false, 1000);
                return;
            }
            closeSent = true;
            closeDeadline = net::NowMs() + kCloseWaitMs;
        }
        if (closeSent && net::Remaining(closeDeadline) == 0) {
            Finish(s, false, 1000);           // 对端没有回 close 帧
            return;
        }
        if (!pendingData) {
            int waitMs = 0;
            if (closeSent) {
                waitMs = net::Remaining(closeDeadline);
            } else {
                // 睡到下一次 ping 或空闲超时，取较早者
                waitMs = std::min(net::Remaining(std::max(lastRxMs, lastPingMs) + kPingIntervalMs),
                                  net::Remaining(lastRxMs + kIdleTimeoutMs));
            }
            int ev = net::Poll(s->wake, fd, net::kPollIn, waitMs);
            if (ev < 0) {
                Finish(s, true, BNETWORK_WEBSOCKET_ERR_IO);
                return;
            }
            if (!(ev & (net::kPollIn | net::kPollHup | net::kPollErr))) continue;
            int n = ReadSome(fd, &rx);
            if (n == net::kRetry) continue;
            if (n <= 0) {
                if (closeSent) {
                    Finish(s, false, 1000);
                } else {
                    Finish(s, true, BNETWORK_WEBSOCKET_ERR_IO);
                }
                return;
            }
            lastRxMs = net::NowMs();
        }
        pendingData = false;
        while (true) {
            sim_ws::Frame frame;
            size_t used = 0;
            sim_ws::DecodeStatus st = sim_ws::DecodeFrame(reinterpret_cast<const uint8_t*>(rx.data()), rx.size(),
                                                          kMaxMessageBytes, &frame, &used);
            if (st == sim_ws::DecodeStatus::NEED_MORE) break;
            if (st == sim_ws::DecodeStatus::ERROR) {
                Finish(s, true, BNETWORK_WEBSOCKET_ERR_PROTOCOL);
                return;
            }
            rx.erase(0, used);
            const uint8_t* payload = reinterpret_cast<const uint8_t*>(frame.payload.data());
            if (frame.opcode == sim_ws::kOpPing) {
                if (!WriteAll(*s, fd, ClientFrame(sim_ws::kOpPong, payload, frame.payload.size()))) {
                    Finish(s, true, BNETWORK_WEBSOCKET_ERR_IO);
                    return;
                }
                continue;
            }
            if (frame.opcode == sim_ws::kOpPong) continue;
            if (frame.opcode == sim_ws::kOpClose) {
                const size_t len = frame.payload.size();
                int code = 1005;
                size_t replyLen = 0;              // 回 close 帧时回显的关闭码字节数
                if (len >= 2) {
                    code = (payload[0] << 8) | payload[1];
                    replyLen = 2;
                } else if (len == 1) {
                    code = 1002;                  // RFC 6455：close 负载要么为空要么至少 2 字节
                }
                if (!closeSent) {
                    WriteAll(*s, fd, ClientFrame(sim_ws::kOpClose, payload, replyLen));
                }
                Finish(s, false, code);
                return;
            }
            std::string message;
            bool binary = false;
            sim_ws::MessageAssembler::Result r = assembler.Push(frame, &message, &binary);
            if (r == sim_ws::MessageAssembler::Result::ERROR) {
                Finish(s, true, BNETWORK_WEBSOCKET_ERR_PROTOCOL);
                return;
            }
            if (r == sim_ws::MessageAssembler::Result::MESSAGE) {
                auto data = std::make_shared<std::string>(std::move(message));
                Post(s, [data, binary](WsSession& w) {
                    if (w.callbacks.message_cb) {
                        w.callbacks.message_cb(w.handle, w.userData, reinterpret_cast<const uint8_t*>(data->data()),
                                               data->size(), binary);
                    }
                });
            }
        }
    }
}

void RunWorker(std::shared_ptr<WsSession> s) {
    sim_ws::WsUrl url;
    sim_ws::ParseWsUrl(s->url, &url);    // Connect 中已校验
    const int64_t deadline = net::NowMs() + s->timeoutMs;
    const std::string port = std::to_string(url.port);
    const net::Socket fd = net::ConnectTcp(url.host.c_str(), port.c_str(), s->wake, s->stopRequested, deadline);
    if (s->stopRequested.load()) {
        if (fd != net::kInvalidSocket) net::CloseSocket(fd);
        return;
    }
    if (fd == net::kInvalidSocket) {
        Finish(s, true, BNETWORK_WEBSOCKET_ERR_CONNECT);
        return;
    }
    std::string rx;
    if (!Handshake(s, fd, url, deadline, &rx)) {
        net::CloseSocket(fd);
        return;
    }
    {
        std::lock_guard<std::mutex> lk(s->mu);
        s->open = !s->closeRequested;
    }
    std::fprintf(stderr, "[WsStub] opened %s\n", s->url.c_str());
    Post(s, [](WsSession& w) {
        if (w.callbacks.opened_cb) w.callbacks.opened_cb(w.handle, w.userData);
    });
    RunOpen(s, fd, std::move(rx));
    net::CloseSocket(fd);
}

}  // namespace

int BNetwork_websocketCreateSession(void** session) {
    if (session == nullptr) return BNETWORK_WEBSOCKET_ERROR;
    auto* h = new Handle{std::make_shared<WsSession>()};
    h->s->handle = h;
    if (!net::CreateWakePair(h->s->wake)) {
        delete h;
        return BNETWORK_WEBSOCKET_ERROR;
    }
    *session = h;
    return BNETWORK_WEBSOCKET_OK;
}

int BNetwork_websocketConnect(void* session, BNetwork_WebsocketConfig* config, BNetwork_WebsocketCallbacks callbacks,
                              void* user_data) {
    if (session == nullptr || config == nullptr || config->url == nullptr) return BNETWORK_WEBSOCKET_ERROR;
    std::shared_ptr<WsSession> s = static_cast<Handle*>(session)->s;
    if (s->connectCalled) {
        std::fprintf(stderr, "[WsStub] connect called twice on one session\n");
        return BNETWORK_WEBSOCKET_ERROR;
    }
    sim_ws::WsUrl url;
    if (!sim_ws::ParseWsUrl(config->url, &url)) {
        std::fprintf(stderr, "[WsStub] invalid url %s\n", config->url);
        return BNETWORK_WEBSOCKET_ERROR;
    }
    if (url.secure) {
        std::fprintf(stderr, "[WsStub] wss:// is not supported by the simulator\n");
        return BNETWORK_WEBSOCKET_ERROR;
    }
    s->connectCalled = true;
    s->url = config->url;
    s->header = config->header != nullptr ? config->header : "";
    s->timeoutMs = config->connect_timeout > 0 ? config->connect_timeout : 10000;
    s->callbacks = callbacks;
    s->userData = user_data;
    s->worker = std::thread([s]() { RunWorker(s); });
    return BNETWORK_WEBSOCKET_OK;
}

int BNetwork_websocketSend(void* session, const uint8_t* data, size_t size, bool is_binary) {
    if (session == nullptr || (data == nullptr && size > 0)) return BNETWORK_WEBSOCKET_ERROR;
    WsSession& s = *static_cast<Handle*>(session)->s;
    {
        std::lock_guard<std::mutex> lk(s.mu);
        if (!s.open || s.closeRequested) return BNETWORK_WEBSOCKET_ERROR;
        s.outQueue.push_back(ClientFrame(is_binary ? sim_ws::kOpBinary : sim_ws::kOpText, data, size));
    }
    net::Wake(s.wake);
    return BNETWORK_WEBSOCKET_OK;
}

int BNetwork_websocketClose(void* session) {
    if (session == nullptr) return BNETWORK_WEBSOCKET_ERROR;
    WsSession& s = *static_cast<Handle*>(session)->s;
    if (!s.connectCalled) return BNETWORK_WEBSOCKET_ERROR;
    {
        std::lock_guard<std::mutex> lk(s.mu);
        s.closeRequested = true;
    }
    net::Wake(s.wake);
    return BNETWORK_WEBSOCKET_OK;
}

int BNetwork_websocketDestroySession(void* session) {
    if (session == nullptr) return BNETWORK_WEBSOCKET_ERROR;
    auto* h = static_cast<Handle*>(session);
    std::shared_ptr<WsSession> s = h->s;
    s->alive.store(false);
    s->stopRequested.store(true);
    net::Wake(s->wake);
    // 不 join：工作线程可能卡在 getaddrinfo（不可中断）。它持有 shared_ptr，看到 stopRequested 后静默退出，
    // 唤醒通道随最后一个 shared_ptr 在 ~WsSession 中关闭
    if (s->worker.joinable()) s->worker.detach();
    delete h;      // 已排队的 lambda 持有 shared_ptr，执行时看到 alive=false 直接返回
    return BNETWORK_WEBSOCKET_OK;
}
