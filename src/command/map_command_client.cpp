#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace {
constexpr const char* kDefaultSocketPath = "/tmp/mapapp_demo_control.sock";

void PrintUsage(const char* argv0) {
    std::fprintf(stderr,
                 "usage: %s [--socket PATH] COMMAND [ARGS...]\n"
                 "\n"
                 "commands:\n"
                 "  ping\n"
                 "  status\n"
                 "  help\n"
                 "  quit\n"
                 "  tap X Y\n"
                 "  drag X1 Y1 X2 Y2 DURATION_MS\n"
                 "  zoom-in\n"
                 "  zoom-out\n"
                 "  set-zoom ZOOM\n"
                 "  set-center LNG LAT\n"
                 "  set-rotation ANGLE\n"
                 "  rotate-by DEGREES\n"
                 "  demo ID\n"
                 "  demo list\n"
                 "  navi status\n"
                 "  navi wait-progress TARGET [TIMEOUT_MS]\n"
                 "  navi pause|resume|pause-toggle|stop\n"
                 "  offline refresh\n"
                 "  offline download CITY_NAME\n"
                 "  offline delete CITY_NAME\n"
                 "  offline list\n"
                 "  offline list downloaded\n"
                 "  offline status\n"
                 "  offline list-cities\n"
                 "  offline list-downloaded\n"
                 "  route-tile download|cancel|delete|status|logs\n"
                 "  reverse-geocode LAT LON\n"
                 "  reverse-geocode status|body\n"
                 "  poi-search nearby KEYWORD CENTER_LAT,CENTER_LNG RADIUS\n"
                 "  poi-search select INDEX\n"
                 "  poi-search status|results\n"
                 "  geocode-search set-keyword NAME\n"
                 "  geocode-search set-city CITY\n"
                 "  geocode-search run\n"
                 "  geocode-search select INDEX\n"
                 "  geocode-search status\n"
                 "  screenshot [PATH]\n",
                 argv0);
}
} // namespace

int main(int argc, char** argv) {
    std::string socket_path = kDefaultSocketPath;
    int argi = 1;
    if (argc >= 3 && std::strcmp(argv[1], "--socket") == 0) {
        socket_path = argv[2];
        argi = 3;
    }
    if (argi >= argc) {
        PrintUsage(argv[0]);
        return 2;
    }

    std::ostringstream line;
    for (int i = argi; i < argc; ++i) {
        if (i > argi) {
            line << ' ';
        }
        line << argv[i];
    }
    line << '\n';
    const std::string payload = line.str();

    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        std::perror("socket");
        return 1;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (socket_path.size() >= sizeof(addr.sun_path)) {
        std::fprintf(stderr, "socket path too long: %s\n", socket_path.c_str());
        ::close(fd);
        return 2;
    }
    std::strncpy(addr.sun_path, socket_path.c_str(), sizeof(addr.sun_path) - 1);

    if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::perror("connect");
        ::close(fd);
        return 1;
    }

    if (::write(fd, payload.c_str(), payload.size()) < 0) {
        std::perror("write");
        ::close(fd);
        return 1;
    }

    std::string response;
    char buf[4096];
    ssize_t n = 0;
    while ((n = ::read(fd, buf, sizeof(buf))) > 0) {
        response.append(buf, static_cast<size_t>(n));
    }
    ::close(fd);
    if (n < 0) {
        std::perror("read");
        return 1;
    }
    std::printf("%s", response.c_str());
    return response.rfind("OK", 0) == 0 ? 0 : 1;
}
