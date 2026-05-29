cmake_minimum_required(VERSION 3.20)
project(ParallelNotary_Solution)

# C++20 standard (inherited by all sub-projects)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# CUDA standard
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# CUDA architecture: sm_86 for RTX 3060 (Windows/local)
# Override at configure time for AWS: -DCMAKE_CUDA_ARCHITECTURES=75 (T4) or 80 (V100)
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
    set(CMAKE_CUDA_ARCHITECTURES 86)
endif()

# VCPKG_ROOT
# Priority:
#   1. Passed via -DVCPKG_ROOT=...
#   2. Environment variable VCPKG_ROOT
#   3. Error
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    if(NOT DEFINED VCPKG_ROOT)
        if(DEFINED ENV{VCPKG_ROOT})
            set(VCPKG_ROOT $ENV{VCPKG_ROOT})
            message(STATUS "VCPKG_ROOT found via environment: ${VCPKG_ROOT}")
        else()
            message(FATAL_ERROR
                "VCPKG_ROOT not set. Please either:\n"
                "  1. Pass it at configure time: cmake .. -DVCPKG_ROOT=C:/vcpkg\n"
                "  2. Set an environment variable: set VCPKG_ROOT=C:/vcpkg"
            )
        endif()
    else()
        message(STATUS "VCPKG_ROOT set via CMake variable: ${VCPKG_ROOT}")
    endif()
endif()

# Shared output directory
# Matches Visual Studio: x64/Debug and x64/Release
set(SHARED_OUTPUT_DIR ${CMAKE_SOURCE_DIR}/x64)
file(MAKE_DIRECTORY ${SHARED_OUTPUT_DIR}/Debug)
file(MAKE_DIRECTORY ${SHARED_OUTPUT_DIR}/Release)
message(STATUS "Shared output directory: ${SHARED_OUTPUT_DIR}")

# Sub-projects
add_subdirectory(ParallelNotary_GPU)
add_subdirectory(ParallelNotary_CPU)
add_subdirectory(ParallelNotary)
add_subdirectory(ParallelNotary_Tests)
add_subdirectory(ParallelNotary_PyLib)

add_dependencies(ParallelNotary ParallelNotary_CPU ParallelNotary_GPU)
add_dependencies(ParallelNotary_Tests ParallelNotary_CPU ParallelNotary_GPU)
add_dependencies(ParallelNotary_PyLib ParallelNotary_CPU ParallelNotary_GPU)

# Copy config files to output directories
# config.json and keys.json are needed at runtime alongside the executable
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    foreach(CONFIG Debug Release)
        file(MAKE_DIRECTORY ${SHARED_OUTPUT_DIR}/${CONFIG})
        configure_file(
            ${CMAKE_SOURCE_DIR}/config.json
            ${SHARED_OUTPUT_DIR}/${CONFIG}/config.json
            COPYONLY
        )
        configure_file(
            ${CMAKE_SOURCE_DIR}/keys.json
            ${SHARED_OUTPUT_DIR}/${CONFIG}/keys.json
            COPYONLY
        )
    endforeach()
else()
    file(MAKE_DIRECTORY ${SHARED_OUTPUT_DIR}/${CMAKE_BUILD_TYPE})
    configure_file(
        ${CMAKE_SOURCE_DIR}/config.json
        ${SHARED_OUTPUT_DIR}/${CMAKE_BUILD_TYPE}/config.json
        COPYONLY
    )
    configure_file(
        ${CMAKE_SOURCE_DIR}/keys.json
        ${SHARED_OUTPUT_DIR}/${CMAKE_BUILD_TYPE}/keys.json
        COPYONLY
    )
endif()