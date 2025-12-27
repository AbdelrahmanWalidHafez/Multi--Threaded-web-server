cmake_minimum_required(VERSION 4.1)
project(untitled2 C)

set(CMAKE_C_STANDARD 11)

add_executable(untitled2
        webdev.c
)


target_link_libraries(untitled2 ws2_32)
