add_executable(telemetry_types_tests types_tests.cpp)
target_link_libraries(telemetry_types_tests PRIVATE telemetry_core)
telemetry_enable_warnings(telemetry_types_tests)

add_test(NAME telemetry_types COMMAND telemetry_types_tests)

add_executable(telemetry_csv_parser_tests csv_parser_tests.cpp)
target_link_libraries(telemetry_csv_parser_tests PRIVATE telemetry_core)
telemetry_enable_warnings(telemetry_csv_parser_tests)

add_test(NAME telemetry_csv_parser COMMAND telemetry_csv_parser_tests)

add_executable(telemetry_validator_tests validator_tests.cpp)
target_link_libraries(telemetry_validator_tests PRIVATE telemetry_core)
target_include_directories(telemetry_validator_tests PRIVATE ../src)
telemetry_enable_warnings(telemetry_validator_tests)

add_test(NAME telemetry_validator COMMAND telemetry_validator_tests)

add_executable(telemetry_loader_tests loader_tests.cpp)
target_link_libraries(telemetry_loader_tests PRIVATE telemetry_core)
telemetry_enable_warnings(telemetry_loader_tests)

add_test(NAME telemetry_loader
    COMMAND telemetry_loader_tests "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mixed_telemetry.csv")

add_executable(telemetry_analyzer_tests analyzer_tests.cpp)
target_link_libraries(telemetry_analyzer_tests PRIVATE telemetry_core)
telemetry_enable_warnings(telemetry_analyzer_tests)

add_test(NAME telemetry_analyzer
    COMMAND telemetry_analyzer_tests "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mixed_telemetry.csv")

add_executable(telemetry_cli_tests cli_tests.cpp)
target_link_libraries(telemetry_cli_tests PRIVATE telemetry_core)
telemetry_enable_warnings(telemetry_cli_tests)
add_test(NAME telemetry_cli COMMAND telemetry_cli_tests)

add_executable(telemetry_report_tests report_tests.cpp)
target_link_libraries(telemetry_report_tests PRIVATE telemetry_core)
telemetry_enable_warnings(telemetry_report_tests)
add_test(NAME telemetry_report COMMAND telemetry_report_tests)

foreach(case IN ITEMS commands analysis input_failures file_output output_failures)
    add_test(NAME telemetry_e2e_${case}
        COMMAND "${CMAKE_COMMAND}"
            "-DAPP=$<TARGET_FILE:vehicle_telemetry_analyzer>"
            "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mixed_telemetry.csv"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}"
            "-DCASE=${case}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_e2e.cmake")
endforeach()
