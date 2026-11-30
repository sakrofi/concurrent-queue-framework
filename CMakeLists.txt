cmake_minimum_required(VERSION 3.20)
project(concurrent-lab CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


include(cmake/Dependencies.cmake)

# ==============================================================================
# Header-only libraries
# ==============================================================================
add_library(queue_lib INTERFACE)
target_include_directories(queue_lib INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(queue_lib INTERFACE
        Boost::headers
        SPSCQueue::SPSCQueue
        readerwriterqueue
)

# Benchmark harness and platform threading support.
find_package(Threads REQUIRED)
add_library(harness_lib STATIC
        harness/harness_runner.cpp
        harness/thread_util.cpp
)
target_link_libraries(harness_lib PUBLIC queue_lib Threads::Threads)
target_compile_definitions(harness_lib PRIVATE LAB_BUILD_TYPE="$<CONFIG>")


# ==============================================================================
# Unit tests
# ==============================================================================
enable_testing()

add_executable(unit_tests
        tests/test_spsc.cpp
        tests/test_harness.cpp
)
target_link_libraries(unit_tests PRIVATE
        queue_lib
        harness_lib
        Catch2::Catch2WithMain
        Threads::Threads
)

include(CTest)
include(Catch)
catch_discover_tests(unit_tests PROPERTIES TIMEOUT 30)

# ==============================================================================
# Benchmark executable
# ==============================================================================
add_executable(benchmarks
        benchmarks/main.cpp
)
target_link_libraries(benchmarks PRIVATE harness_lib)
