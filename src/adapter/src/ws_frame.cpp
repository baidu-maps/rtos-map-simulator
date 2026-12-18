#include "ws_frame.h"

#include <cctype>
#include <cstring>

namespace sim_ws {

namespace {

const char kGuid[] = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";

uint32_t Rol(uint32_t v, int n) { return (v << n) | (v >> (32 - n)); }

std::string Lower(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

std::string Trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t')) {
        ++b;
    }
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r')) {
        --e;
    }
    return s.substr(b, e - b);
}

bool IsKnownOpcode(uint8_t op) {
    return op == kOpContinuation || op == kOpText || op == kOpBinary || op == kOpClose || op == kOpPing ||
           op == kOpPong;
}

}  // namespace

bool ParseWsUrl(const std::string& url, WsUrl* out) {
    WsUrl u;
    std::string rest;
    if (url.compare(0, 5, "ws://") == 0) {
        rest = url.substr(5);
        u.port = 80;
    } else if (url.compare(0, 6, "wss://") == 0) {
        rest = url.substr(6);
        u.secure = true;
        u.port = 443;
    } else {
        return false;
    }
    size_t slash = rest.find_first_of("/?");
    std::string hostport = rest.substr(0, slash);
    if (slash != std::string::npos) {
        u.path = rest.substr(slash);
        if (u.path[0] == '?') u.path = "/" + u.path;
    }
    size_t colon = hostport.rfind(':');
    if (colon != std::string::npos) {
        std::string port = hostport.substr(colon + 1);
        if (port.empty() || port.size() > 5) return false;
        for (char c : port) {
            if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        }
        int value = std::stoi(port);
        if (value <= 0 || value > 65535) return false;
        u.port = value;
        hostport = hostport.substr(0, colon);
    }
    if (hostport.empty()) return false;
    u.host = hostport;
    *out = u;
    return true;
}

std::string Base64Encode(const uint8_t* data, size_t len) {
    static const char kTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((len + 2) / 3 * 4);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1 < len) v |= static_cast<uint32_t>(data[i + 1]) << 8;
        if (i + 2 < len) v |= data[i + 2];
        out.push_back(kTable[(v >> 18) & 0x3F]);
        out.push_back(kTable[(v >> 12) & 0x3F]);
        out.push_back(i + 1 < len ? kTable[(v >> 6) & 0x3F] : '=');
        out.push_back(i + 2 < len ? kTable[v & 0x3F] : '=');
    }
    return out;
}

void Sha1(const uint8_t* data, size_t len, uint8_t out[20]) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    std::string msg(reinterpret_cast<const char*>(data), len);
    msg.push_back(static_cast<char>(0x80));
    while (msg.size() % 64 != 56) {
        msg.push_back('\0');
    }
    uint64_t bits = static_cast<uint64_t>(len) * 8;
    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<char>((bits >> (i * 8)) & 0xFF));
    }
    for (size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i) {
            const uint8_t* p = reinterpret_cast<const uint8_t*>(msg.data() + chunk + i * 4);
            w[i] = (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
                   (static_cast<uint32_t>(p[2]) << 8) | p[3];
        }
        for (int i = 16; i < 80; ++i) {
            w[i] = Rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
            else { f = b ^ c ^ d; k = 0xCA62C1D6; }
            uint32_t t = Rol(a, 5) + f + e + k + w[i];
            e = d; d = c; c = Rol(b, 30); b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    for (int i = 0; i < 5; ++i) {
        out[i * 4] = static_cast<uint8_t>(h[i] >> 24);
        out[i * 4 + 1] = static_cast<uint8_t>(h[i] >> 16);
        out[i * 4 + 2] = static_cast<uint8_t>(h[i] >> 8);
        out[i * 4 + 3] = static_cast<uint8_t>(h[i]);
    }
}

std::string ComputeAccept(const std::string& key) {
    std::string src = key + kGuid;
    uint8_t digest[20];
    Sha1(reinterpret_cast<const uint8_t*>(src.data()), src.size(), digest);
    return Base64Encode(digest, sizeof(digest));
}

std::string BuildHandshakeRequest(const WsUrl& url, const std::string& key, const std::string& extraHeader) {
    const bool defaultPort = url.port == (url.secure ? 443 : 80);
    std::string host = defaultPort ? url.host : url.host + ":" + std::to_string(url.port);
    return "GET " + url.path + " HTTP/1.1\r\n"
           "Host: " + host + "\r\n"
           "Upgrade: websocket\r\n"
           "Connection: Upgrade\r\n"
           "Sec-WebSocket-Key: " + key + "\r\n"
           "Sec-WebSocket-Version: 13\r\n" + extraHeader + "\r\n";
}

HandshakeStatus CheckHandshakeResponse(const std::string& resp, const std::string& key, size_t* headerEnd) {
    size_t end = resp.find("\r\n\r\n");
    if (end == std::string::npos) {
        return HandshakeStatus::NEED_MORE;
    }
    std::string head = resp.substr(0, end);
    size_t lineEnd = head.find("\r\n");
    std::string status = head.substr(0, lineEnd);
    if (status.compare(0, 5, "HTTP/") != 0 || status.find(" 101") == std::string::npos) {
        return HandshakeStatus::FAIL;
    }
    bool upgrade = false;
    bool accept = false;
    const std::string expected = ComputeAccept(key);
    size_t pos = lineEnd == std::string::npos ? head.size() : lineEnd + 2;
    while (pos < head.size()) {
        size_t next = head.find("\r\n", pos);
        std::string line = head.substr(pos, next == std::string::npos ? std::string::npos : next - pos);
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string name = Lower(Trim(line.substr(0, colon)));
            std::string value = Trim(line.substr(colon + 1));
            if (name == "upgrade" && Lower(value).find("websocket") != std::string::npos) upgrade = true;
            if (name == "sec-websocket-accept" && value == expected) accept = true;
        }
        if (next == std::string::npos) break;
        pos = next + 2;
    }
    if (!upgrade || !accept) {
        return HandshakeStatus::FAIL;
    }
    *headerEnd = end + 4;
    return HandshakeStatus::OK;
}

std::string EncodeFrame(uint8_t opcode, const uint8_t* payload, size_t len, const uint8_t mask[4]) {
    std::string out;
    out.reserve(len + 14);
    out.push_back(static_cast<char>(0x80 | (opcode & 0x0F)));
    if (len < 126) {
        out.push_back(static_cast<char>(0x80 | len));
    } else if (len <= 0xFFFF) {
        out.push_back(static_cast<char>(0x80 | 126));
        out.push_back(static_cast<char>((len >> 8) & 0xFF));
        out.push_back(static_cast<char>(len & 0xFF));
    } else {
        out.push_back(static_cast<char>(0x80 | 127));
        for (int i = 7; i >= 0; --i) {
            out.push_back(static_cast<char>((static_cast<uint64_t>(len) >> (i * 8)) & 0xFF));
        }
    }
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<char>(mask[i]));
    }
    for (size_t i = 0; i < len; ++i) {
        out.push_back(static_cast<char>(payload[i] ^ mask[i % 4]));
    }
    return out;
}

DecodeStatus DecodeFrame(const uint8_t* buf, size_t len, size_t maxPayload, Frame* out, size_t* consumed) {
    if (len < 2) return DecodeStatus::NEED_MORE;
    const bool fin = (buf[0] & 0x80) != 0;
    const uint8_t opcode = buf[0] & 0x0F;
    if ((buf[0] & 0x70) != 0 || !IsKnownOpcode(opcode)) return DecodeStatus::ERROR;
    const bool masked = (buf[1] & 0x80) != 0;
    uint64_t payloadLen = buf[1] & 0x7F;
    size_t pos = 2;
    if (payloadLen == 126) {
        if (len < 4) return DecodeStatus::NEED_MORE;
        payloadLen = (static_cast<uint64_t>(buf[2]) << 8) | buf[3];
        pos = 4;
    } else if (payloadLen == 127) {
        if (len < 10) return DecodeStatus::NEED_MORE;
        if (buf[2] & 0x80) return DecodeStatus::ERROR;
        payloadLen = 0;
        for (int i = 0; i < 8; ++i) {
            payloadLen = (payloadLen << 8) | buf[2 + i];
        }
        pos = 10;
    }
    if (opcode >= kOpClose && (!fin || payloadLen > 125)) return DecodeStatus::ERROR;
    if (payloadLen > maxPayload) return DecodeStatus::ERROR;
    uint8_t mask[4] = {0, 0, 0, 0};
    if (masked) {
        if (len < pos + 4) return DecodeStatus::NEED_MORE;
        std::memcpy(mask, buf + pos, 4);
        pos += 4;
    }
    if (len < pos + payloadLen) return DecodeStatus::NEED_MORE;
    out->fin = fin;
    out->opcode = opcode;
    out->payload.assign(reinterpret_cast<const char*>(buf + pos), static_cast<size_t>(payloadLen));
    if (masked) {
        for (size_t i = 0; i < out->payload.size(); ++i) {
            out->payload[i] = static_cast<char>(out->payload[i] ^ mask[i % 4]);
        }
    }
    *consumed = pos + static_cast<size_t>(payloadLen);
    return DecodeStatus::OK;
}

MessageAssembler::Result MessageAssembler::Push(const Frame& frame, std::string* message, bool* isBinary) {
    if (frame.opcode == kOpContinuation) {
        if (!inMessage_) return Result::ERROR;
    } else if (frame.opcode == kOpText || frame.opcode == kOpBinary) {
        if (inMessage_) {
            inMessage_ = false;
            buffer_.clear();
            return Result::ERROR;
        }
        inMessage_ = true;
        binary_ = frame.opcode == kOpBinary;
        buffer_.clear();
    } else {
        return Result::ERROR;
    }
    if (buffer_.size() + frame.payload.size() > maxMessage_) {
        inMessage_ = false;
        buffer_.clear();
        return Result::ERROR;
    }
    buffer_ += frame.payload;
    if (!frame.fin) return Result::NEED_MORE;
    inMessage_ = false;
    message->swap(buffer_);
    buffer_.clear();
    *isBinary = binary_;
    return Result::MESSAGE;
}

}  // namespace sim_ws
