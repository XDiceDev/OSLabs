cmake_minimum_required(VERSION 3.16)
project(lab2 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(process STATIC process.c process.h)
target_include_directories(process PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(process_demo main.c)
target_link_libraries(process_demo PRIVATE process)

add_executable(child_demo child.c)