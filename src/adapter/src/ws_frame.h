#pragma once

// 模拟器 WebSocket 客户端的纯函数部分（RFC 6455），不涉及 socket 与线程，主机单测覆盖。

#include <cstddef>
#include <cstdint>
#include <string>

namespace sim_ws {

struct WsUrl {
    bool secure = false;     // wss://
    std::string host;
    int port = 80;
    std::string path = "/";  // 含 query
};

// 支持 ws://host[:port][/path] 与 wss://...；格式错误返回 false
bool ParseWsUrl(const std::string& url, WsUrl* out);

std::string Base64Encode(const uint8_t* data, size_t len);
void Sha1(const uint8_t* data, size_t len, uint8_t out[20]);
// Sec-WebSocket-Accept = base64(sha1(key + GUID))
std::string ComputeAccept(const std::string& key);

// extraHeader 为 "Key: Value\r\n" 拼接，可为空
std::string BuildHandshakeRequest(const WsUrl& url, const std::string& key, const std::string& extraHeader);

enum class HandshakeStatus { NEED_MORE, OK, FAIL };
// 检查服务端响应：101 + Upgrade: websocket + 正确的 Accept。OK 时 *headerEnd 为响应头结束位置（之后可能已有帧数据）
HandshakeStatus CheckHandshakeResponse(const std::string& resp, const std::string& key, size_t* headerEnd);

enum Opcode : uint8_t {
    kOpContinuation = 0x0,
    kOpText = 0x1,
    kOpBinary = 0x2,
    kOpClose = 0x8,
    kOpPing = 0x9,
    kOpPong = 0xA,
};

// 客户端帧：FIN=1，带掩码
std::string EncodeFrame(uint8_t opcode, const uint8_t* payload, size_t len, const uint8_t mask[4]);

struct Frame {
    bool fin = false;
    uint8_t opcode = 0;
    std::string payload;     // 已去掩码
};

enum class DecodeStatus { NEED_MORE, OK, ERROR };
// 从 buf 解出一帧；OK 时 *consumed 为该帧字节数。保留位非 0、控制帧分片或超过 125 字节、负载超过 maxPayload 返回 ERROR
DecodeStatus DecodeFrame(const uint8_t* buf, size_t len, size_t maxPayload, Frame* out, size_t* consumed);

// 数据帧分片重组。控制帧不要传入
class MessageAssembler {
public:
    explicit MessageAssembler(size_t maxMessage) : maxMessage_(maxMessage) {}
    enum class Result { NEED_MORE, MESSAGE, ERROR };
    // MESSAGE 时 *message / *isBinary 为完整消息
    Result Push(const Frame& frame, std::string* message, bool* isBinary);

private:
    size_t maxMessage_;
    bool inMessage_ = false;
    bool binary_ = false;
    std::string buffer_;
};

}  // namespace sim_ws
