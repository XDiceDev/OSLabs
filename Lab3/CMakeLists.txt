cmake_minimum_required(VERSION 3.16)

project(lab3 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(runtime STATIC runtime.c runtime.h)

target_link_libraries(runtime PUBLIC Threads::Threads)

add_executable(counter main.c)

target_link_libraries(counter PRIVATE runtime)