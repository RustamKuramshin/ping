#include "ping.hpp"

#include "icmp.hpp"
#include "stats.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <thread>
#include <unistd.h>

namespace ping {

static volatile sig_atomic_t g_stop = 0;

static void on_sigint(int) {
    g_stop = 1;
}

static std::string sockaddr_to_ip(const sockaddr_in& addr) {
    char buf[INET_ADDRSTRLEN] = {};
    if (inet_ntop(AF_INET, &addr.sin_addr, buf, sizeof(buf)) == nullptr) {
        return "?";
    }
    return buf;
}

static int set_recv_timeout(int sock, int timeout_ms) {
    timeval tv{};
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    return setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
}

static addrinfo* resolve_ipv4(const std::string& host, std::string* resolved_ip) {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_RAW;
    hints.ai_protocol = IPPROTO_ICMP;

    addrinfo* res = nullptr;
    const int rc = getaddrinfo(host.c_str(), nullptr, &hints, &res);
    if (rc != 0) {
        return nullptr;
    }

    if (resolved_ip) {
        const auto* sin = reinterpret_cast<const sockaddr_in*>(res->ai_addr);
        *resolved_ip = sockaddr_to_ip(*sin);
    }
    return res;
}

int run_ping(const Options& opt) {
    std::string dest_ip;
    addrinfo* res = resolve_ipv4(opt.host, &dest_ip);
    if (res == nullptr) {
        std::cerr << "ping: cannot resolve " << opt.host << "\n";
        return 2;
    }

    sockaddr_in dest{};
    std::memcpy(&dest, res->ai_addr, sizeof(dest));
    dest.sin_port = 0;
    freeaddrinfo(res);

    const int sock = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    if (set_recv_timeout(sock, opt.timeout_ms) != 0) {
        perror("setsockopt(SO_RCVTIMEO)");
        close(sock);
        return 1;
    }

    std::signal(SIGINT, on_sigint);

    std::cout << "PING " << opt.host;
    if (!dest_ip.empty()) {
        std::cout << " (" << dest_ip << ")";
    }
    std::cout << ": " << opt.payload_size << " data bytes\n";

    const std::uint16_t identifier = static_cast<std::uint16_t>(getpid() & 0xFFFF);

    std::size_t transmitted = 0;
    std::size_t received = 0;
    RttStats rtt;

    const auto interval = std::chrono::duration<double>(opt.interval_seconds);

    for (std::uint16_t seq = 0; !g_stop; ++seq) {
        if (opt.count >= 0 && static_cast<int>(seq) >= opt.count) {
            break;
        }

        std::vector<std::uint8_t> payload(opt.payload_size, 0xA5);
        const auto icmp = build_icmp_echo_request(identifier, seq, payload);

        const auto t0 = std::chrono::steady_clock::now();

        const ssize_t sent = sendto(sock,
                                    icmp.data(),
                                    icmp.size(),
                                    0,
                                    reinterpret_cast<const sockaddr*>(&dest),
                                    sizeof(dest));
        if (sent < 0) {
            perror("sendto");
        } else {
            ++transmitted;
        }

        bool got_reply = false;
        while (!g_stop) {
            std::uint8_t buf[65536];
            sockaddr_in from{};
            socklen_t from_len = sizeof(from);

            const ssize_t n = recvfrom(sock,
                                       buf,
                                       sizeof(buf),
                                       0,
                                       reinterpret_cast<sockaddr*>(&from),
                                       &from_len);
            if (n < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    std::cout << "Request timeout for icmp_seq " << seq << "\n";
                    break;
                }
                perror("recvfrom");
                break;
            }

            const auto parsed = parse_ipv4_icmp_echo_reply(buf, static_cast<std::size_t>(n));
            if (!parsed) {
                continue;
            }
            if (parsed->identifier != identifier || parsed->sequence != seq) {
                continue;
            }

            const auto t1 = std::chrono::steady_clock::now();
            const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

            ++received;
            rtt.add(ms);

            const std::string from_ip = sockaddr_to_ip(from);
            std::cout.setf(std::ios::fixed);
            std::cout.precision(3);
            std::cout << parsed->icmp_bytes << " bytes from " << from_ip << ": icmp_seq=" << seq
                      << " ttl=" << static_cast<int>(parsed->ttl) << " time=" << ms << " ms\n";
            got_reply = true;
            break;
        }

        (void)got_reply;

        const auto t_after = std::chrono::steady_clock::now();
        const auto next_send = t0 + std::chrono::duration_cast<std::chrono::steady_clock::duration>(interval);
        if (t_after < next_send) {
            std::this_thread::sleep_until(next_send);
        }
    }

    std::cout << "\n--- " << opt.host << " ping statistics ---\n";
    std::cout << transmitted << " packets transmitted, " << received << " packets received";
    if (transmitted > 0) {
        const double loss = (static_cast<double>(transmitted - received) / static_cast<double>(transmitted)) * 100.0;
        std::cout.setf(std::ios::fixed);
        std::cout.precision(1);
        std::cout << ", " << loss << "% packet loss\n";
    } else {
        std::cout << "\n";
    }

    if (rtt.n > 0) {
        std::cout.setf(std::ios::fixed);
        std::cout.precision(3);
        std::cout << "round-trip min/avg/max/stddev = " << rtt.min_ms << "/" << rtt.avg() << "/" << rtt.max_ms
                  << "/" << rtt.stddev() << " ms\n";
    }

    close(sock);
    return 0;
}

} // namespace ping
