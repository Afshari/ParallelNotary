cmake_minimum_required(VERSION 3.20)
project(ParallelNotary_Tests)

enable_testing()

# C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CTEST_OUTPUT_ON_FAILURE ON)

# Find CUDA Toolkit
find_package(CUDAToolkit REQUIRED)


# Fetch Google Test automatically
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
# Prevent overriding the parent project's compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Test executable
add_executable(ParallelNotary_Tests
    test.cpp
)

# Include headers from ParallelNotary_GPU
target_include_directories(ParallelNotary_Tests PRIVATE
    ${CMAKE_SOURCE_DIR}/../ParallelNotary_GPU/inc
)

# Link against Google Test and the GPU static library
target_link_libraries(ParallelNotary_Tests PRIVATE
    gtest_main
    ${CMAKE_SOURCE_DIR}/../x64/Debug/ParallelNotary_GPU.lib
	CUDA::cudart
)

# Enable CTest integration
include(GoogleTest)

add_test(NAME ParallelNotary_Tests COMMAND ParallelNotary_Tests)

set_tests_properties(ParallelNotary_Tests PROPERTIES
    ENVIRONMENT "PATH=${CUDAToolkit_BIN_DIR};$ENV{PATH}"
)