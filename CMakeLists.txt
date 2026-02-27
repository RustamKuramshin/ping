cmake_minimum_required(VERSION 3.20)
project(ping)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_executable(ping src/main.cpp)

target_compile_options(ping PRIVATE -Wall -Wextra -Wpedantic)