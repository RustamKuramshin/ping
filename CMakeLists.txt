cmake_minimum_required(VERSION 3.20)
project(ping)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PING_COMMON_WARNINGS -Wall -Wextra -Wpedantic)

add_library(ping_core
        src/cli.cpp
        src/icmp.cpp
        src/ping.cpp
)
target_include_directories(ping_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(ping_core PRIVATE ${PING_COMMON_WARNINGS})

add_executable(ping src/main.cpp)
target_link_libraries(ping PRIVATE ping_core)
target_compile_options(ping PRIVATE ${PING_COMMON_WARNINGS})

enable_testing()

add_executable(checksum_test tests/checksum_test.cpp)
target_link_libraries(checksum_test PRIVATE ping_core)
target_compile_options(checksum_test PRIVATE ${PING_COMMON_WARNINGS})
add_test(NAME checksum_test COMMAND checksum_test)

add_executable(icmp_packet_test tests/icmp_packet_test.cpp)
target_link_libraries(icmp_packet_test PRIVATE ping_core)
target_compile_options(icmp_packet_test PRIVATE ${PING_COMMON_WARNINGS})
add_test(NAME icmp_packet_test COMMAND icmp_packet_test)