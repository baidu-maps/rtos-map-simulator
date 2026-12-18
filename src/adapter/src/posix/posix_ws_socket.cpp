#include "ws_socket.h"

#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace sim_ws::net {
namespace {

bool SetNonBlocking(int fd) {
    const int flags = fcntl(fd, F_GETFL, 0);
    return flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

int IoResult(int result) {
    return result < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
        ? kRetry : result;
}

} // namespace

bool CreateWakePair(WakePair& wake) {
    int fds[2];
    if (pipe(fds) != 0) return false;
    if (!SetNonBlocking(fds[0]) || !SetNonBlocking(fds[1])) {
        close(fds[0]);
        close(fds[1]);
        return false;
    }
    wake = {static_cast<Socket>(fds[0]), static_cast<Socket>(fds[1])};
    return true;
}

void CloseWakePair(const WakePair& wake) {
    if (wake.reader != kInvalidSocket) close(static_cast<int>(wake.reader));
    if (wake.writer != kInvalidSocket) close(static_cast<int>(wake.writer));
}

void Wake(const WakePair& wake) {
    const char byte = 1;
    (void)!write(static_cast<int>(wake.writer), &byte, 1);
}

void CloseSocket(Socket socket) {
    close(static_cast<int>(socket));
}

int Poll(const WakePair& wake, Socket socket, int events, int timeoutMs) {
    pollfd fds[2] = {{static_cast<int>(socket), 0, 0}, {static_cast<int>(wake.reader), POLLIN, 0}};
    if (events & kPollIn) fds[0].events |= POLLIN;
    if (events & kPollOut) fds[0].events |= POLLOUT;
    if (poll(fds, 2, timeoutMs) < 0) {
        return errno == EINTR ? 0 : -1;
    }
    if (fds[1].revents & POLLIN) {
        char buf[64];
        while (read(fds[1].fd, buf, sizeof(buf)) > 0) {
        }
    }
    int revents = 0;
    if (fds[0].revents & POLLIN) revents |= kPollIn;
    if (fds[0].revents & POLLOUT) revents |= kPollOut;
    if (fds[0].revents & (POLLERR | POLLNVAL)) revents |= kPollErr;
    if (fds[0].revents & POLLHUP) revents |= kPollHup;
    return revents;
}

int Send(Socket socket, const char* data, int size) {
#ifdef MSG_NOSIGNAL
    constexpr int flags = MSG_NOSIGNAL;
#else
    constexpr int flags = 0;
#endif
    return IoResult(static_cast<int>(send(static_cast<int>(socket), data, size, flags)));
}

int Receive(Socket socket, char* data, int size) {
    return IoResult(static_cast<int>(recv(static_cast<int>(socket), data, size, 0)));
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
        const int fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) continue;
        if (!SetNonBlocking(fd)) {
            close(fd);
            continue;
        }
#ifdef SO_NOSIGPIPE
        const int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#endif
        int result = connect(fd, ai->ai_addr, ai->ai_addrlen);
        if (result != 0 && errno == EINPROGRESS) {
            while (Remaining(deadline) > 0 && !stopRequested.load()) {
                const int events = Poll(wake, static_cast<Socket>(fd), kPollOut, Remaining(deadline));
                if (events < 0) break;
                if (events & (kPollOut | kPollErr | kPollHup)) {
                    int error = 0;
                    socklen_t size = sizeof(error);
                    result = getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) == 0 && error == 0 ? 0 : -1;
                    break;
                }
            }
        }
        if (result == 0) {
            connected = static_cast<Socket>(fd);
            break;
        }
        close(fd);
    }
    freeaddrinfo(addresses);
    return connected;
}

} // namespace sim_ws::net
