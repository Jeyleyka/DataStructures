cmake_minimum_required(VERSION 3.20)

project(data_structures LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(data_structures INTERFACE)

target_include_directories(data_structures INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(data_structures INTERFACE cxx_std_20)

include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(list_tests
    tests/list_test.cpp
)

target_link_libraries(list_tests PRIVATE
    data_structures
    GTest::gtest_main
)

add_executable(tuple_tests
    tests/tuple_test.cpp
)

target_link_libraries(tuple_tests PRIVATE
    data_structures
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(list_tests)
gtest_discover_tests(tuple_tests)
