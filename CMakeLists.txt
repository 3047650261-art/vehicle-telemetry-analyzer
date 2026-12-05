cmake_minimum_required(VERSION 3.20)

project(VehicleTelemetryAnalyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(vehicle_analyzer main.cpp)

if(MSVC)
    target_compile_options(vehicle_analyzer PRIVATE /W4)
else()
    target_compile_options(vehicle_analyzer PRIVATE
        -Wall
        -Wextra
        -pedantic
    )
endif()
