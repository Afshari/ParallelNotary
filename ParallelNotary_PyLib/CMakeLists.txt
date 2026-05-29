cmake_minimum_required(VERSION 3.20)
project(ParallelNotary_PyLib CUDA CXX)

# C++20 and CUDA standards
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
    set(CMAKE_CUDA_ARCHITECTURES 86)
endif()

# Find Python and CUDA
find_package(Python3 REQUIRED COMPONENTS Interpreter Development)
find_package(CUDAToolkit REQUIRED)

# Find Boost (uses BOOST_ROOT environment variable)
set(Boost_NO_WARN_NEW_VERSIONS 1)
find_package(Boost 1.91 REQUIRED COMPONENTS json)
link_directories(${Boost_LIBRARY_DIRS})

# pybind11 - header only, point at our local copy
set(PYBIND11_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/inc/pybind11/..)

# Source files
set(PYLIB_SOURCES
    src/Bindings.cpp
)

# Shared library - Python requires a shared library (.so on Linux, .pyd on Windows)
add_library(ParallelNotary_PyLib SHARED ${PYLIB_SOURCES})

# No lib prefix on Linux (Python expects parallelnotary.so, not libparallelnotary.so)
set_target_properties(ParallelNotary_PyLib PROPERTIES
    PREFIX ""
    OUTPUT_NAME "parallelnotary"
)

# Include directories
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_include_directories(ParallelNotary_PyLib PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/../ParallelNotary_GPU/inc
        ${Python3_INCLUDE_DIRS}
        ${VCPKG_ROOT}/installed/x64-windows/include
    )
else()
    target_include_directories(ParallelNotary_PyLib PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/../ParallelNotary_GPU/inc
        ${Python3_INCLUDE_DIRS}
    )
endif()

# Link against GPU, CPU, Python, CUDA
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_link_libraries(ParallelNotary_PyLib PRIVATE
        ParallelNotary_GPU
        ParallelNotary_CPU
        ${Python3_LIBRARIES}
        CUDA::cudart_static
        ${VCPKG_ROOT}/installed/x64-windows/lib/gmp.lib
        Boost::json
    )
else()
    target_link_libraries(ParallelNotary_PyLib PRIVATE
        ParallelNotary_GPU
        ParallelNotary_CPU
        ${Python3_LIBRARIES}
        CUDA::cudart_static
        gmp
        Boost::json
    )
endif()

# Copy to shared output directory after build
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    add_custom_command(TARGET ParallelNotary_PyLib POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_PyLib>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/parallelnotary.pyd
    )
else()
    add_custom_command(TARGET ParallelNotary_PyLib POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_PyLib>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/parallelnotary.so
    )
endif()