#include "cli.hpp"

#include <cstdlib>
#include <getopt.h>

namespace ping {

std::string usage() {
    return "usage: ping [-c count] [-i interval] [-W timeout_ms] [-s payload_bytes] host\n";
}

static std::optional<long> parse_long(const char* s) {
    if (s == nullptr || *s == '\0') {
        return std::nullopt;
    }
    char* end = nullptr;
    const long v = std::strtol(s, &end, 10);
    if (end == s || *end != '\0') {
        return std::nullopt;
    }
    return v;
}

static std::optional<double> parse_double(const char* s) {
    if (s == nullptr || *s == '\0') {
        return std::nullopt;
    }
    char* end = nullptr;
    const double v = std::strtod(s, &end);
    if (end == s || *end != '\0') {
        return std::nullopt;
    }
    return v;
}

std::optional<Options> parse_args(int argc, char** argv, std::string* error) {
    Options opt;

    opterr = 0;
    int ch = 0;
    while ((ch = getopt(argc, argv, "hc:i:W:s:")) != -1) {
        switch (ch) {
        case 'h':
            opt.help = true;
            break;
        case 'c': {
            const auto v = parse_long(optarg);
            if (!v || *v <= 0) {
                if (error) {
                    *error = "-c: ожидается положительное целое число";
                }
                return std::nullopt;
            }
            opt.count = static_cast<int>(*v);
            break;
        }
        case 'i': {
            const auto v = parse_double(optarg);
            if (!v || *v <= 0.0) {
                if (error) {
                    *error = "-i: ожидается положительное число (секунды)";
                }
                return std::nullopt;
            }
            opt.interval_seconds = *v;
            break;
        }
        case 'W': {
            const auto v = parse_long(optarg);
            if (!v || *v <= 0) {
                if (error) {
                    *error = "-W: ожидается положительное целое число (мс)";
                }
                return std::nullopt;
            }
            opt.timeout_ms = static_cast<int>(*v);
            break;
        }
        case 's': {
            const auto v = parse_long(optarg);
            if (!v || *v < 0) {
                if (error) {
                    *error = "-s: ожидается неотрицательное целое число (байты)";
                }
                return std::nullopt;
            }
            // Keep it conservative; avoids fragmentation and keeps examples simple.
            if (*v > 1400) {
                if (error) {
                    *error = "-s: слишком большой payload (макс 1400)";
                }
                return std::nullopt;
            }
            opt.payload_size = static_cast<std::size_t>(*v);
            break;
        }
        case '?':
        default:
            if (error) {
                *error = "неизвестный аргумент";
            }
            return std::nullopt;
        }
    }

    if (opt.help) {
        return opt;
    }

    if (optind >= argc) {
        if (error) {
            *error = "не задан host";
        }
        return std::nullopt;
    }

    opt.host = argv[optind];
    if (opt.host.empty()) {
        if (error) {
            *error = "host пустой";
        }
        return std::nullopt;
    }

    return opt;
}

} // namespace ping
