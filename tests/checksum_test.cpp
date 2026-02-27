#include "icmp.hpp"

#include <cstdint>
#include <iostream>
#include <vector>

static int fail(const char* msg) {
    std::cerr << "FAIL: " << msg << "\n";
    return 1;
}

int main() {
    // Internet checksum sanity vector.
    const std::vector<std::uint8_t> data = {
        0x00, 0x01, 0xF2, 0x03, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
    };

    const std::uint16_t csum = ping::internet_checksum(data);
    if (csum != 0x3219U) {
        std::cerr << "got=0x" << std::hex << csum << " expected=0x3219\n";
        return fail("checksum vector mismatch");
    }

    const std::vector<std::uint8_t> odd = {0x12, 0x34, 0x56};
    const std::uint16_t csum_odd = ping::internet_checksum(odd);
    if (csum_odd != 0x97CBU) {
        return fail("odd-length checksum vector mismatch");
    }

    return 0;
}
