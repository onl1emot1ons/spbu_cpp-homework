cmake_minimum_required(VERSION 3.16)
project(hw5 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(http_client http_client.cpp)
target_link_libraries(http_client PRIVATE ws2_32)

find_package(Threads REQUIRED)
add_executable(http_server http_server.cpp)
target_link_libraries(http_server PRIVATE ws2_32 Threads::Threads)

add_executable(check_paths tests/check_paths.cpp)
