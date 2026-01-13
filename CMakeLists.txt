cmake_minimum_required(VERSION 3.10)
project(SPICE-Lite)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenMP Support
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    link_libraries(OpenMP::OpenMP_CXX)
endif()

include_directories(include)

# Source files
file(GLOB_RECURSE SOURCES "src/*.cpp")

# Executable
add_executable(spice_lite ${SOURCES})

# Compiler flags
if(MSVC)
    target_compile_options(spice_lite PRIVATE /W4)
else()
    target_compile_options(spice_lite PRIVATE -Wall -Wextra -O3)
endif()
