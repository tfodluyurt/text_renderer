cmake_minimum_required(VERSION 3.22.1)

project(stubborn)

set(CMAKE_C_STANDARD 11)

add_executable(stubborn
    main.c
)

target_include_directories(stubborn PRIVATE
    third_party/stb
)

add_executable(fontaine
    fontaine.c
)

target_include_directories(fontaine PRIVATE
    third_party/stb
)

add_library(stb_dependencies INTERFACE)

target_include_directories(stb_dependencies INTERFACE
    third_party/stb
)

if(UNIX)
    target_link_libraries(stb_dependencies INTERFACE m)
endif()

target_link_libraries(stubborn PRIVATE stb_dependencies)
target_link_libraries(fontaine PRIVATE stb_dependencies)