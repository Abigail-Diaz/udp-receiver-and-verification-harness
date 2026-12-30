#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

volatile std::sig_atomic_t interrupted = 0;

void handle_stop_signal(int /*sig*/)
{
    interrupted = 1;
}

bool install_signal_handlers()
{
    struct sigaction sa{};
    sa.sa_handler = handle_stop_signal;
    sigemptyset(&sa.sa_mask);

    sa.sa_flags = 0;

    if (::sigaction(SIGINT, &sa, nullptr) < 0)
    {
        std::perror("sigaction(SIGINT)");
        return false;
    }

    if (::sigaction(SIGTERM, &sa, nullptr) < 0)
    {
        std::perror("sigaction(SIGTERM)");
        return false;
    }

    return true;
}

int main()
{
    // handle SIGINT and SIGTERM for graceful shutdown
    if (!install_signal_handlers())
    {
        return 1;
    }

    const int port = 9000;

    // allocate an IPv4 UDP socket descriptor
    const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);

    if (fd < 0)
    {
        std::perror("socket");
        return 1;
    }

    // create address
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<std::uint16_t>(port));
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    // accept IPv4 datagrams on port 9000 across all local interfaces (0.0.0.0).
    if (::bind(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0)
    {
        std::perror("bind");
        ::close(fd);
        return 1;
    }

    std::cerr << "Listening on port " << port << "...\n";

    std::cout << "Press CTRL + C to exit..." << std::endl;

    uint8_t buf[2048];
    sockaddr_in peer{};
    socklen_t peer_len = sizeof(peer);

    uint64_t count = 0;

    while (!interrupted)
    {
        peer_len = sizeof(peer);

        const ssize_t n =
            ::recvfrom(fd, buf, sizeof(buf), 0, reinterpret_cast<sockaddr*>(&peer), &peer_len);

        if (n < 0)
        {
            // EINTR - caused by SIGTERM or SIGINT signal
            if (errno == EINTR)
            {
                continue;
            }
            std::perror("recvfrom");
            std::cerr << "recvfrom failure. "
                      << "{\"received\": " << count << "}\n";
            ::close(fd);
            return 1;
        }
        ++count;
    }

    std::cout << "Terminating program gracefully...\n";

    ::close(fd);

    return 0;
}