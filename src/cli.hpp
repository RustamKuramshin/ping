#pragma once

#include <cstddef>
#include <optional>
#include <string>

namespace ping {

struct Options {
    std::string host;
    int count = -1;                // -1 = infinite
    double interval_seconds = 1.0; // delay between pings
    int timeout_ms = 1000;         // recv timeout per request
    std::size_t payload_size = 56; // like classic ping (56 data bytes)
    bool help = false;
};

std::string usage();

// On error returns std::nullopt and fills error (human-readable message).
std::optional<Options> parse_args(int argc, char** argv, std::string* error);

} // namespace ping
