cmake_minimum_required(VERSION 3.15)

project(OrderMatchingEngine LANGUAGES CXX)

set(BUILD_TESTING ON CACHE BOOL "Build testing" FORCE)
include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

add_library(matching_engine
    src/matching_engine.cpp
    src/order_book.cpp
)

target_include_directories(matching_engine
    PUBLIC
        include
)

target_link_libraries(matching_engine
    PUBLIC
        Threads::Threads
)

target_compile_options(matching_engine
    PRIVATE
        -Wall -Wextra -Wpedantic
)

add_executable(order_matching_engine
    src/main.cpp
)

target_link_libraries(order_matching_engine
    PRIVATE
        matching_engine
)

add_executable(order_matching_benchmark
    benchmarks/benchmark.cpp
)

target_link_libraries(order_matching_benchmark
    PRIVATE
        matching_engine
)

find_package(GTest QUIET)

if(GTest_FOUND)
    add_executable(matching_engine_tests
        tests/matching_engine_tests.cpp
    )

    target_link_libraries(matching_engine_tests
        PRIVATE
            matching_engine
            GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(matching_engine_tests)
else()
    add_executable(order_matching_smoke_tests
        tests/smoke_tests.cpp
    )

    target_link_libraries(order_matching_smoke_tests
        PRIVATE
            matching_engine
    )

    add_test(NAME order_matching_smoke_tests COMMAND order_matching_smoke_tests)
    message(STATUS "GTest not found. Using smoke tests instead.")
endif()
