#include "icmp.hpp"

#include <arpa/inet.h> // htons/ntohs
#include <cstring>     // memcpy

namespace ping {

std::uint16_t internet_checksum(const std::uint8_t* data, std::size_t len) {
    std::uint32_t sum = 0;

    for (std::size_t i = 0; i + 1 < len; i += 2) {
        const std::uint16_t word = static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[i]) << 8U |
                                                             static_cast<std::uint16_t>(data[i + 1]));
        sum += word;
        sum = (sum & 0xFFFFU) + (sum >> 16U);
    }

    if ((len % 2U) == 1U) {
        const std::uint16_t word = static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[len - 1]) << 8U);
        sum += word;
        sum = (sum & 0xFFFFU) + (sum >> 16U);
    }

    // Final fold in case the last addition produced a carry.
    sum = (sum & 0xFFFFU) + (sum >> 16U);
    return static_cast<std::uint16_t>(~sum);
}

std::uint16_t internet_checksum(const std::vector<std::uint8_t>& data) {
    return internet_checksum(data.data(), data.size());
}

std::vector<std::uint8_t> build_icmp_echo_request(std::uint16_t identifier,
                                                  std::uint16_t sequence,
                                                  const std::vector<std::uint8_t>& payload) {
    std::vector<std::uint8_t> packet(sizeof(IcmpEchoHeader) + payload.size());

    IcmpEchoHeader hdr{};
    hdr.type = 8; // Echo Request
    hdr.code = 0;
    hdr.checksum = 0;
    hdr.identifier = htons(identifier);
    hdr.sequence = htons(sequence);

    std::memcpy(packet.data(), &hdr, sizeof(hdr));
    if (!payload.empty()) {
        std::memcpy(packet.data() + sizeof(hdr), payload.data(), payload.size());
    }

    const std::uint16_t csum = internet_checksum(packet);
    const std::uint16_t csum_net = htons(csum);
    std::memcpy(packet.data() + offsetof(IcmpEchoHeader, checksum), &csum_net, sizeof(csum_net));

    return packet;
}

static std::optional<std::size_t> parse_ipv4_header_len(const std::uint8_t* packet, std::size_t len) {
    if (len < 20) {
        return std::nullopt;
    }
    const std::uint8_t vihl = packet[0];
    const std::uint8_t version = (vihl >> 4U) & 0x0FU;
    if (version != 4) {
        return std::nullopt;
    }
    const std::uint8_t ihl = vihl & 0x0FU;
    const std::size_t header_len = static_cast<std::size_t>(ihl) * 4U;
    if (header_len < 20 || header_len > len) {
        return std::nullopt;
    }
    return header_len;
}

std::optional<ParsedIcmpEchoReply> parse_ipv4_icmp_echo_reply(const std::uint8_t* packet, std::size_t len) {
    const auto ip_header_len_opt = parse_ipv4_header_len(packet, len);
    if (!ip_header_len_opt) {
        return std::nullopt;
    }

    const std::size_t ip_header_len = *ip_header_len_opt;
    if (len < ip_header_len + sizeof(IcmpEchoHeader)) {
        return std::nullopt;
    }

    const std::uint8_t ttl = packet[8];
    const std::uint8_t* icmp = packet + ip_header_len;
    const std::size_t icmp_len = len - ip_header_len;

    const std::uint8_t type = icmp[0];
    const std::uint8_t code = icmp[1];
    if (type != 0 || code != 0) {
        return std::nullopt;
    }

    // Verify checksum for basic sanity.
    if (internet_checksum(icmp, icmp_len) != 0) {
        return std::nullopt;
    }

    std::uint16_t id_net = 0;
    std::uint16_t seq_net = 0;
    std::memcpy(&id_net, icmp + offsetof(IcmpEchoHeader, identifier), sizeof(id_net));
    std::memcpy(&seq_net, icmp + offsetof(IcmpEchoHeader, sequence), sizeof(seq_net));

    ParsedIcmpEchoReply out{};
    out.identifier = ntohs(id_net);
    out.sequence = ntohs(seq_net);
    out.ttl = ttl;
    out.icmp_bytes = icmp_len;
    return out;
}

} // namespace ping
