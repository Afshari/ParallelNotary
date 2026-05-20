cmake_minimum_required(VERSION 3.20)
project(ParallelNotary_CPU)

# C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Boost (uses BOOST_ROOT environment variable)
set(Boost_NO_WARN_NEW_VERSIONS 1)
find_package(Boost 1.91 REQUIRED COMPONENTS json)
link_directories(${Boost_LIBRARY_DIRS})

# CPU source files
set(CPU_SOURCES
    src/CLParser.cpp
    src/Config.cpp
    src/FileIO.cpp
    src/HasherSignerThread.cpp
    src/HasherVerifierThread.cpp
    src/Keys.cpp
    src/KGeneratorThread.cpp
    src/Notary.cpp
    src/SigningPipeline.cpp
    src/SigningReaderThread.cpp
    src/SigningWriterThread.cpp
    src/VerifyPipeline.cpp
    src/VerifyReaderThread.cpp
    src/VerifyWriterThread.cpp
)

# Static library
add_library(ParallelNotary_CPU STATIC ${CPU_SOURCES})

# Include directories:
#   - own inc/ folder
#   - GPU project headers (CPU depends on GPU types)
#   - Boost root
target_include_directories(ParallelNotary_CPU PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../ParallelNotary_GPU/inc
    ${Boost_INCLUDE_DIRS}
)

# Link Boost.JSON
target_link_libraries(ParallelNotary_CPU PRIVATE
    Boost::json
)

if(CMAKE_GENERATOR MATCHES "Visual Studio")
    add_custom_command(TARGET ParallelNotary_CPU POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_CPU>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/$<CONFIG>/ParallelNotary_CPU.lib
    )
else()
    add_custom_command(TARGET ParallelNotary_CPU POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:ParallelNotary_CPU>
            ${CMAKE_CURRENT_SOURCE_DIR}/../x64/${CMAKE_BUILD_TYPE}/libParallelNotary_CPU.a
    )
endif()