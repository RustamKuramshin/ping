#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace ping {

#pragma pack(push, 1)
struct IcmpEchoHeader {
    std::uint8_t type;
    std::uint8_t code;
    std::uint16_t checksum;
    std::uint16_t identifier;
    std::uint16_t sequence;
};
#pragma pack(pop)

static_assert(sizeof(IcmpEchoHeader) == 8);

std::uint16_t internet_checksum(const std::uint8_t* data, std::size_t len);
std::uint16_t internet_checksum(const std::vector<std::uint8_t>& data);

std::vector<std::uint8_t> build_icmp_echo_request(std::uint16_t identifier,
                                                  std::uint16_t sequence,
                                                  const std::vector<std::uint8_t>& payload);

struct ParsedIcmpEchoReply {
    std::uint16_t identifier;
    std::uint16_t sequence;
    std::uint8_t ttl;
    std::size_t icmp_bytes;
};

// Expect an IPv4 packet with an ICMP Echo Reply (type 0) payload.
// Returns std::nullopt if packet is malformed or not an Echo Reply.
std::optional<ParsedIcmpEchoReply> parse_ipv4_icmp_echo_reply(const std::uint8_t* packet,
                                                              std::size_t len);

} // namespace ping
