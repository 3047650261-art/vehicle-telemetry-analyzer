cmake_minimum_required(VERSION 3.20)

project(VehicleTelemetryAnalyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(telemetry_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -pedantic)
    endif()
endfunction()

add_library(telemetry_core STATIC
    src/types.cpp
    src/csv_parser.cpp
    src/validator.cpp
    src/loader.cpp
    src/analyzer.cpp
    src/cli.cpp
    src/report.cpp
    src/report_file_io.cpp
)
target_include_directories(telemetry_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
telemetry_enable_warnings(telemetry_core)

add_executable(vehicle_telemetry_analyzer src/main.cpp)
target_link_libraries(vehicle_telemetry_analyzer PRIVATE telemetry_core)
telemetry_enable_warnings(vehicle_telemetry_analyzer)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
