cmake_minimum_required(VERSION 3.16)
project(SmogCast LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(smogcast_core
    src/data_loader.cpp
    src/serial.cpp
    src/reductions.cpp
    src/forecasting.cpp
)
target_include_directories(smogcast_core PUBLIC include)

if (MSVC)
    target_compile_options(smogcast_core PRIVATE /O2 /W4)
else()
    target_compile_options(smogcast_core PRIVATE -O2 -Wall -Wextra -Wpedantic)
endif()

add_executable(smogcast src/main.cpp)
target_link_libraries(smogcast PRIVATE smogcast_core)

add_executable(test_serial tests/test_serial.cpp)
target_link_libraries(test_serial PRIVATE smogcast_core)

enable_testing()
add_test(NAME serial_unit COMMAND test_serial)
