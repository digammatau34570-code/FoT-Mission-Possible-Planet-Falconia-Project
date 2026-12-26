cmake_minimum_required(VERSION 3.16)
project(PiRover CXX)

set(CMAKE_CXX_STANDARD 17)

add_executable(PiRover main.cpp
        sensor_hal.c)

if(UNIX AND NOT APPLE AND EXISTS "/usr/include/lgpio.h")
    # Compiling on the actual Raspberry Pi
    target_link_libraries(PiRover lgpio)
else()
    # Compiling on PC/Mac without a Raspberry Pi
    target_include_directories(PiRover PRIVATE mock_gpio)
endif()

project(PiRover C CXX)
add_executable(PiRover "Raspberry Pi Rover Control (C++)/main.cpp" "Raspberry Pi Rover Control (C++)/sensor_hal.c")

