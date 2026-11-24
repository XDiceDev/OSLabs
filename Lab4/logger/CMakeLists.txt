cmake_minimum_required(VERSION 3.16)

project(logger LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_subdirectory(../port ${CMAKE_CURRENT_BINARY_DIR}/port)

add_executable(logger main.c)

target_link_libraries(logger PRIVATE port)