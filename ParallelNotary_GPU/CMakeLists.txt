cmake_minimum_required(VERSION 3.20)
project(ParallelNotary_GPU CUDA CXX)

# C++20 and CUDA standards
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# CUDA architecture: sm_86 for RTX 3060 (Windows)
# sm_75 for T4 (AWS g4dn), sm_80 for V100 (AWS p3)
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
    set(CMAKE_CUDA_ARCHITECTURES 86)
endif()


if(CMAKE_GENERATOR MATCHES "Visual Studio")
    if(NOT DEFINED VCPKG_ROOT)
        if(DEFINED ENV{VCPKG_ROOT})
            set(VCPKG_ROOT $ENV{VCPKG_ROOT})
        else()
            message(FATAL_ERROR "VCPKG_ROOT not set. Pass -DVCPKG_ROOT=... or set environment variable VCPKG_ROOT")
        endif()
    endif()
endif()

# GPU source files (.cu files only - no kernel.cu, that has main())
set(GPU_SOURCES
    src/gpu/CGBNCheck.cu
    src/gpu/GPUMath.cu
)

# Static library
find_package(CUDAToolkit REQUIRED)
add_library(ParallelNotary_GPU STATIC ${GPU_SOURCES})

# No relocatable device code (matches VS setting)
set_target_properties(ParallelNotary_GPU PROPERTIES
    CUDA_SEPARABLE_COMPILATION OFF
)

# Include directories:
#   - own inc/ folder (contains CGBN headers and GPU headers)
#   - vcpkg include path (for GMP)
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_include_directories(ParallelNotary_GPU PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/inc
        ${VCPKG_ROOT}/installed/x64-windows/include
    )
    target_link_libraries(ParallelNotary_GPU PRIVATE
        ${VCPKG_ROOT}/installed/x64-windows/lib/gmp.lib
        CUDA::cudart_static
    )
else()
    target_include_directories(ParallelNotary_GPU PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/inc
    )
    target_link_libraries(ParallelNotary_GPU PRIVATE
        gmp
        CUDA::cudart_static
    )
endif()

# Copy to shared output directory after build
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    add_custom_command(TARGET ParallelNotary_GPU POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_GPU>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary_GPU.lib
    )
else()
    add_custom_command(TARGET ParallelNotary_GPU POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_GPU>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/libParallelNotary_GPU.a
    )
endif()