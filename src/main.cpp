#include "cli.hpp"
#include "ping.hpp"

#include <iostream>

int main(int argc, char** argv) {
    std::string error;
    const auto opt = ping::parse_args(argc, argv, &error);
    if (!opt) {
        if (!error.empty()) {
            std::cerr << "ping: " << error << "\n";
        }
        std::cerr << ping::usage();
        return 2;
    }

    if (opt->help) {
        std::cout << ping::usage();
        return 0;
    }

    return ping::run_ping(*opt);
}