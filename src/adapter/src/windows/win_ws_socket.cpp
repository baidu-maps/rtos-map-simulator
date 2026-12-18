#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include "ws_socket.h"

#include <cstdio>

namespace sim_ws::net {
namespace {

bool EnsureWinsock() {
    static const bool ok = []() {
        WSADATA wsa{};
        return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
    }();
    return ok;
}

bool SetNonBlocking(SOCKET socket) {
    u_long mode = 1;
    return ioctlsocket(socket, FIONBIO, &mode) == 0;
}

int IoResult(int result) {
    if (result != SOCKET_ERROR) return result;
    const int error = WSAGetLastError();
    return error == WSAEWOULDBLOCK || error == WSAEINTR ? kRetry : -1;
}

} // namespace

bool CreateWakePair(WakePair& wake) {
    if (!EnsureWinsock()) return false;

    // select 只接受 socket。用一个向自身发送数据的 UDP 回环 socket 唤醒工作线程。
    const SOCKET fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd == INVALID_SOCKET) return false;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    auto* address = reinterpret_cast<sockaddr*>(&addr);
    int len = sizeof(addr);
    if (bind(fd, address, len) != 0 ||
        getsockname(fd, address, &len) != 0 ||
        connect(fd, address, len) != 0 ||
        !SetNonBlocking(fd)) {
        closesocket(fd);
        return false;
    }
    wake = {fd, fd};
    return true;
}

void CloseWakePair(const WakePair& wake) {
    if (wake.reader != kInvalidSocket) closesocket(wake.reader);
}

void Wake(const WakePair& wake) {
    const char byte = 1;
    (void)send(wake.writer, &byte, 1, 0);
}

void CloseSocket(Socket socket) {
    closesocket(socket);
}

int Poll(const WakePair& wake, Socket socket, int events, int timeoutMs) {
    fd_set readfds, writefds, exceptfds;
    FD_ZERO(&readfds);
    FD_ZERO(&writefds);
    FD_ZERO(&exceptfds);
    FD_SET(wake.reader, &readfds);
    if (events & kPollIn) FD_SET(socket, &readfds);
    if (events & kPollOut) FD_SET(socket, &writefds);
    FD_SET(socket, &exceptfds);
    timeval timeout{};
    timeout.tv_sec = timeoutMs / 1000;
    timeout.tv_usec = (timeoutMs % 1000) * 1000;
    if (select(0, &readfds, &writefds, &exceptfds, &timeout) == SOCKET_ERROR) {
        return WSAGetLastError() == WSAEINTR ? 0 : -1;
    }
    if (FD_ISSET(wake.reader, &readfds)) {
        char buf[64];
        while (recv(wake.reader, buf, sizeof(buf), 0) > 0) {
        }
    }
    int revents = 0;
    if (FD_ISSET(socket, &readfds)) revents |= kPollIn;
    if (FD_ISSET(socket, &writefds)) revents |= kPollOut;
    if (FD_ISSET(socket, &exceptfds)) revents |= kPollErr;
    return revents;
}

int Send(Socket socket, const char* data, int size) {
    return IoResult(send(socket, data, size, 0));
}

int Receive(Socket socket, char* data, int size) {
    return IoResult(recv(socket, data, size, 0));
}

Socket ConnectTcp(const char* host, const char* port, const WakePair& wake,
                  const std::atomic<bool>& stopRequested, std::int64_t deadline) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* addresses = nullptr;
    if (getaddrinfo(host, port, &hints, &addresses) != 0 || addresses == nullptr) {
        std::fprintf(stderr, "[WsStub] resolve failed host=%s\n", host);
        return kInvalidSocket;
    }
    Socket connected = kInvalidSocket;
    for (auto* ai = addresses; ai != nullptr && !stopRequested.load(); ai = ai->ai_next) {
        const SOCKET fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd == INVALID_SOCKET) continue;
        if (!SetNonBlocking(fd)) {
            closesocket(fd);
            continue;
        }
        int result = connect(fd, ai->ai_addr, static_cast<int>(ai->ai_addrlen));
        const int error = result == 0 ? 0 : WSAGetLastError();
        if (error == WSAEWOULDBLOCK || error == WSAEINPROGRESS) {
            while (Remaining(deadline) > 0 && !stopRequested.load()) {
                const int events = Poll(wake, fd, kPollOut, Remaining(deadline));
                if (events < 0) break;
                if (events & (kPollOut | kPollErr)) {
                    int socketError = 0;
                    int size = sizeof(socketError);
                    result = getsockopt(fd, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&socketError), &size) == 0
                        && socketError == 0 ? 0 : -1;
                    break;
                }
            }
        }
        if (result == 0) {
            connected = fd;
            break;
        }
        closesocket(fd);
    }
    freeaddrinfo(addresses);
    return connected;
}

} // namespace sim_ws::net
