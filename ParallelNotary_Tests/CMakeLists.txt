cmake_minimum_required(VERSION 3.20)
project(ParallelNotary_Tests)

enable_testing()

# C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CTEST_OUTPUT_ON_FAILURE ON)

# Find CUDA Toolkit
find_package(CUDAToolkit REQUIRED)

# Find Boost (uses BOOST_ROOT environment variable)
set(Boost_NO_WARN_NEW_VERSIONS 1)
find_package(Boost 1.91 REQUIRED COMPONENTS json)
link_directories(${Boost_LIBRARY_DIRS})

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

# Test source files (pch.cpp excluded - CMake does not need it)
set(TEST_SOURCES
    CGBNTests.cpp
    CLParserTests.cpp
    ComputePublicKeyTests.cpp
    ConfigTests.cpp
    ECDSATests.cpp
    FileIOTests.cpp
    HasherSignerThreadTests.cpp
    HasherVerifierThreadTests.cpp
    KeysTests.cpp
    KGeneratorThreadTests.cpp
    ModInvNTests.cpp
    ModInvTests.cpp
    ModMultNTests.cpp
    ModMultTests.cpp
    ModNegNTests.cpp
    ModNegTests.cpp
    ModSqrTests.cpp
    ModSubNTests.cpp
    ModSubTests.cpp
    NotaryBatchTests.cpp
    NotaryTests.cpp
    SHA256Tests.cpp
    SigningPipelineTests.cpp
    SigningReaderThreadTests.cpp
    SigningWriterThreadTests.cpp
    SignStepsTests.cpp
    VerifyPipelineTests.cpp
    VerifyReaderThreadTests.cpp
    VerifyWriterThreadTests.cpp
)

# Test executable
add_executable(ParallelNotary_Tests ${TEST_SOURCES})

# Include directories:
#   - current source dir for pch.h and TestHelpers.h
#   - main project, CPU, and GPU headers
target_include_directories(ParallelNotary_Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../ParallelNotary/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../ParallelNotary_CPU/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../ParallelNotary_GPU/inc
)

# Link against Google Test, GPU static library, CUDA, and Boost.JSON
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_link_libraries(ParallelNotary_Tests PRIVATE
        gtest_main
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary_CPU.lib
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary_GPU.lib
        CUDA::cudart
        Boost::json
    )
else()
    target_link_libraries(ParallelNotary_Tests PRIVATE
        gtest_main
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/libParallelNotary_CPU.a
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/libParallelNotary_GPU.a
        CUDA::cudart
        Boost::json
        gmp
    )
endif()

# Enable CTest integration
include(GoogleTest)

add_test(NAME ParallelNotary_Tests COMMAND ParallelNotary_Tests)

set_tests_properties(ParallelNotary_Tests PROPERTIES
    ENVIRONMENT "PATH=${CUDAToolkit_BIN_DIR};$ENV{PATH}"
)

if(CMAKE_GENERATOR MATCHES "Visual Studio")
    add_custom_command(TARGET ParallelNotary_Tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_Tests>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary_Tests.exe
    )
else()
    add_custom_command(TARGET ParallelNotary_Tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_Tests>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/ParallelNotary_Tests
    )
endif()