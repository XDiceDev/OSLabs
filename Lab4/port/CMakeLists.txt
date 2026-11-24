add_library(port STATIC port.c port.h)

target_include_directories(port PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})