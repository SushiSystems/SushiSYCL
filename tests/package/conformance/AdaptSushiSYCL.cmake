# AdaptSushiSYCL.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Tells SYCL-CTS how SushiSYCL compiles a program: the target SYCL::SYCL and the function its
# cmake/AddSYCLExecutable.cmake asks each implementation for.

set(CMAKE_CXX_STANDARD 17)

add_library(SYCL::SYCL INTERFACE IMPORTED GLOBAL)
target_link_libraries(SYCL::SYCL INTERFACE SushiSYCL::SushiSYCL)

# add_sycl_executable_implementation(NAME <program> OBJECT_LIBRARY <library> TESTS <source>...)
#   Compiles the sources into <library> through sushisycl++ and links <program> from it. The library
#   compiles with what the suite adds to the program later, so it reads the program's properties.
function(add_sycl_executable_implementation)
    cmake_parse_arguments(PARSE_ARGV 0 args "" "NAME;OBJECT_LIBRARY" "TESTS")
    add_library(${args_OBJECT_LIBRARY} OBJECT ${args_TESTS})
    add_executable(${args_NAME} $<TARGET_OBJECTS:${args_OBJECT_LIBRARY}>)
    add_sycl_to_target(TARGET ${args_OBJECT_LIBRARY} SOURCES ${args_TESTS})
    set_target_properties(${args_OBJECT_LIBRARY} PROPERTIES
        INCLUDE_DIRECTORIES $<TARGET_PROPERTY:${args_NAME},INCLUDE_DIRECTORIES>
        COMPILE_DEFINITIONS $<TARGET_PROPERTY:${args_NAME},COMPILE_DEFINITIONS>
        COMPILE_OPTIONS $<TARGET_PROPERTY:${args_NAME},COMPILE_OPTIONS>
        COMPILE_FEATURES $<TARGET_PROPERTY:${args_NAME},COMPILE_FEATURES>
        POSITION_INDEPENDENT_CODE ON)
endfunction()
