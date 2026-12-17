cmake_minimum_required(VERSION 3.16)
project(ServerDiskCapacityMonitor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(disk_monitor_models INTERFACE)
target_include_directories(disk_monitor_models INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(disk_monitor_core
    src/csv_parser.cpp
    src/json_parser.cpp
    src/validators.cpp
    src/alert_evaluator.cpp
    src/output_formatter.cpp
)
target_include_directories(disk_monitor_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(alerts
    src/main.cpp
)
target_link_libraries(alerts PRIVATE disk_monitor_core)

enable_testing()
add_executable(alerts_tests
    tests/test_main.cpp
)
target_link_libraries(alerts_tests PRIVATE disk_monitor_core)
add_test(NAME alerts_tests COMMAND alerts_tests)
