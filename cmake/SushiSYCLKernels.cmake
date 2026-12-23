# SushiSYCLKernels.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Compiles the sources of this tree that hold kernels, through the sushisycl++ this tree builds.

# The folder sushisycl++ is built in, outside the generator expressions OBJECT_DEPENDS cannot read.
set(SUSHISYCL_DRIVER_FOLDER "${PROJECT_BINARY_DIR}/applications")

# The first clang that replaces a kernel's entry point with a launch in the host pass. An older one
# accepts the same source and drops every kernel in silence.
set(SUSHISYCL_FRONT_END_MINIMUM 23)

# Sets <out> to the clang++ that compiles kernels: SY_FRONT_END, else the compiler of the tree when
# it is new enough, else an empty string.
function(sushisycl_find_front_end out)
    set(front_end "")
    get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(is_multi_config OR NOT TARGET sushisycl_cxx)
        message(STATUS "Kernel tests: off, they need the applications and a one-type generator")
    elseif(SY_FRONT_END)
        execute_process(
            COMMAND "${SY_FRONT_END}" -dumpversion
            OUTPUT_VARIABLE version
            RESULT_VARIABLE result
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
        if(NOT result EQUAL 0 OR version VERSION_LESS SUSHISYCL_FRONT_END_MINIMUM)
            message(FATAL_ERROR
                "SY_FRONT_END='${SY_FRONT_END}' is not a clang++ of version "
                "${SUSHISYCL_FRONT_END_MINIMUM} or later (it answers '${version}').")
        endif()
        set(front_end "${SY_FRONT_END}")
        message(STATUS "Kernel tests: compiled by ${front_end} (clang ${version})")
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
           AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
           AND NOT CMAKE_CXX_COMPILER_VERSION VERSION_LESS SUSHISYCL_FRONT_END_MINIMUM)
        set(front_end "${CMAKE_CXX_COMPILER}")
        message(STATUS "Kernel tests: compiled by the compiler of the tree")
    else()
        message(STATUS
            "Kernel tests: off, they need clang ${SUSHISYCL_FRONT_END_MINIMUM}; name one with "
            "-DSY_FRONT_END=<clang++>")
    endif()
    set(${out} "${front_end}" PARENT_SCOPE)
endfunction()

# sushisycl_compile_kernels(<target> FRONT_END <clang++> TARGETS <name>...)
#   Compiles every source of <target> through sushisycl++ for the named targets.
function(sushisycl_compile_kernels target)
    cmake_parse_arguments(ARG "" "FRONT_END" "TARGETS" ${ARGN})
    if("${ARG_FRONT_END}" STREQUAL "" OR NOT ARG_TARGETS OR ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "sushisycl_compile_kernels(${target}): FRONT_END and TARGETS only.")
    endif()
    set(driver "${SUSHISYCL_DRIVER_FOLDER}/sushisycl++${CMAKE_EXECUTABLE_SUFFIX}")
    set(launcher ${CMAKE_CXX_COMPILER_LAUNCHER} "${driver}" --front-end "${ARG_FRONT_END}" --launch)
    set_target_properties(${target} PROPERTIES CXX_COMPILER_LAUNCHER "${launcher}")

    list(JOIN ARG_TARGETS "," targets)
    target_compile_options(${target} PRIVATE -fsycl "-fsycl-targets=${targets}")

    get_target_property(sources ${target} SOURCES)
    set_property(SOURCE ${sources} APPEND PROPERTY OBJECT_DEPENDS "${driver}")
    add_dependencies(${target} sushisycl_cxx)
endfunction()
