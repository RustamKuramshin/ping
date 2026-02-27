#include "icmp.hpp"

#include <arpa/inet.h>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

static int fail(const char* msg) {
    std::cerr << "FAIL: " << msg << "\n";
    return 1;
}

static std::vector<std::uint8_t> build_ipv4_icmp_echo_reply_packet(std::uint8_t ttl,
                                                                   std::uint16_t id,
                                                                   std::uint16_t seq,
                                                                   const std::vector<std::uint8_t>& payload) {
    // Minimal IPv4 header (20 bytes) + ICMP Echo Reply
    std::vector<std::uint8_t> ip(20, 0);
    ip[0] = 0x45; // v4, IHL=5
    const std::uint16_t total_len = htons(static_cast<std::uint16_t>(20 + sizeof(ping::IcmpEchoHeader) + payload.size()));
    std::memcpy(&ip[2], &total_len, sizeof(total_len));
    ip[8] = ttl;
    ip[9] = 1; // ICMP

    ping::IcmpEchoHeader hdr{};
    hdr.type = 0; // Echo Reply
    hdr.code = 0;
    hdr.checksum = 0;
    hdr.identifier = htons(id);
    hdr.sequence = htons(seq);

    std::vector<std::uint8_t> pkt;
    pkt.reserve(ip.size() + sizeof(hdr) + payload.size());
    pkt.insert(pkt.end(), ip.begin(), ip.end());
    const std::size_t icmp_offset = pkt.size();
    pkt.insert(pkt.end(), reinterpret_cast<std::uint8_t*>(&hdr), reinterpret_cast<std::uint8_t*>(&hdr) + sizeof(hdr));
    pkt.insert(pkt.end(), payload.begin(), payload.end());

    const std::uint16_t csum = ping::internet_checksum(pkt.data() + icmp_offset, pkt.size() - icmp_offset);
    const std::uint16_t csum_net = htons(csum);
    std::memcpy(pkt.data() + icmp_offset + offsetof(ping::IcmpEchoHeader, checksum), &csum_net, sizeof(csum_net));
    return pkt;
}

int main() {
    {
        const std::vector<std::uint8_t> payload = {1, 2, 3, 4};
        const auto req = ping::build_icmp_echo_request(0x1234U, 0x0001U, payload);
        if (req.size() != sizeof(ping::IcmpEchoHeader) + payload.size()) {
            return fail("unexpected request size");
        }
        if (req[0] != 8 || req[1] != 0) {
            return fail("unexpected request type/code");
        }
        if (ping::internet_checksum(req) != 0) {
            return fail("request checksum does not validate");
        }
    }

    {
        const auto pkt = build_ipv4_icmp_echo_reply_packet(64, 0xBEEFU, 7, {0xAA, 0xBB});
        const auto parsed = ping::parse_ipv4_icmp_echo_reply(pkt.data(), pkt.size());
        if (!parsed) {
            return fail("failed to parse valid echo reply");
        }
        if (parsed->ttl != 64) {
            return fail("TTL mismatch");
        }
        if (parsed->identifier != 0xBEEFU || parsed->sequence != 7) {
            return fail("id/seq mismatch");
        }
        if (parsed->icmp_bytes != sizeof(ping::IcmpEchoHeader) + 2) {
            return fail("icmp length mismatch");
        }
    }

    {
        std::vector<std::uint8_t> too_short = {0x45};
        if (ping::parse_ipv4_icmp_echo_reply(too_short.data(), too_short.size())) {
            return fail("expected parse failure on short packet");
        }
    }

    return 0;
}
