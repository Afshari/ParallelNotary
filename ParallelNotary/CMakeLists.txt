cmake_minimum_required(VERSION 3.20)
project(ParallelNotary)

# C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find CUDA Toolkit
find_package(CUDAToolkit REQUIRED)

# Find Boost (uses BOOST_ROOT environment variable)
set(Boost_NO_WARN_NEW_VERSIONS 1)
find_package(Boost 1.91 REQUIRED COMPONENTS json)
link_directories(${Boost_LIBRARY_DIRS})

# Source files
set(SOURCES
    src/AppRunner.cpp
    main.cpp
)

# Main executable
add_executable(ParallelNotary ${SOURCES})

# Include directories:
#   - own inc/ folder
#   - CPU project headers
#   - Boost root
target_include_directories(ParallelNotary PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../ParallelNotary_CPU/inc
    ${Boost_INCLUDE_DIRS}
)

# Link against CPU lib, GPU lib, CUDA, and Boost.JSON
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_link_libraries(ParallelNotary PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary_CPU.lib
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary_GPU.lib
        CUDA::cudart_static
        Boost::json
    )
else()
    target_link_libraries(ParallelNotary PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/libParallelNotary_CPU.a
        ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/libParallelNotary_GPU.a
        CUDA::cudart_static
        Boost::json
    )
endif()

# Copy exe to shared output directory after build
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    add_custom_command(TARGET ParallelNotary POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary.exe
    )
else()
    add_custom_command(TARGET ParallelNotary POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/ParallelNotary.exe
    )
endif()