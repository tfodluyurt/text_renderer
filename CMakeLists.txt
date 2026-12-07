cmake_minimum_required(VERSION 3.22.1)

project(stubborn)

set(CMAKE_C_STANDARD 11)

add_executable(stubborn
    main.c
)

target_include_directories(stubborn PRIVATE
    third_party/stb
)