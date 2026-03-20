cmake_minimum_required(VERSION 3.16)
project(sa_annealing LANGUAGES CXX)

option(BUILD_TESTS "Build tests" ON)
option(BUILD_BENCHMARKS "Build benchmarks" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
find_package(Threads REQUIRED)

# Library (header-only)
add_library(sa_annealing INTERFACE)
target_include_directories(sa_annealing INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(sa_annealing INTERFACE Threads::Threads)

# Tests
if(BUILD_TESTS)
    enable_testing()
    file(GLOB TEST_SOURCES tests/*.cpp)
    foreach(test_src ${TEST_SOURCES})
        get_filename_component(test_name ${test_src} NAME_WE)
        add_executable(${test_name} ${test_src})
        target_link_libraries(${test_name} sa_annealing)
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()
endif()

# Benchmarks
if(BUILD_BENCHMARKS)
    file(GLOB BENCH_SOURCES benchmarks/*.cpp)
    foreach(bench_src ${BENCH_SOURCES})
        get_filename_component(bench_name ${bench_src} NAME_WE)
        add_executable(${bench_name} ${bench_src})
        target_link_libraries(${bench_name} sa_annealing)
    endforeach()
endif()

# Examples
file(GLOB EXAMPLE_SOURCES examples/*.cpp)
foreach(example_src ${EXAMPLE_SOURCES})
    get_filename_component(example_name ${example_src} NAME_WE)
    add_executable(${example_name} ${example_src})
    target_link_libraries(${example_name} sa_annealing)
endforeach()
