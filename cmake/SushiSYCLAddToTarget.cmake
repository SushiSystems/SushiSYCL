# SushiSYCLAddToTarget.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The functions a consumer of the installed package compiles its kernels with.

include("${CMAKE_CURRENT_LIST_DIR}/SushiSYCLCompile.cmake")

# sushisycl_expand_targets(<out> <name>...)
#   Sets <out> to the architectures the names stand for. The word this-machine stands for the CPU and
#   the GPUs of the machine that configures, and any-machine for the targets whose code runs on every
#   GPU SushiSYCL supports. sushisycl++ answers once for a list in a configure run.
function(sushisycl_expand_targets out)
    set(names ${ARGN})
    if("this-machine" IN_LIST names OR "any-machine" IN_LIST names)
        list(JOIN names "," list)
        get_property(names GLOBAL PROPERTY "SUSHISYCL_EXPANDED_${list}")
        if(NOT names)
            get_target_property(driver SushiSYCL::Compiler LOCATION)
            execute_process(
                COMMAND "${driver}" --expand-targets "${list}"
                RESULT_VARIABLE result
                OUTPUT_VARIABLE names
                ERROR_VARIABLE notes
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_STRIP_TRAILING_WHITESPACE)
            if(NOT result EQUAL 0)
                message(FATAL_ERROR "'${list}' names no targets of SushiSYCL (${result}): ${notes}")
            endif()
            string(REGEX REPLACE "[\r\n]+" ";" names "${names}")
            message(STATUS "SushiSYCL compiles '${list}' for ${names}")
            if(notes)
                message(STATUS "${notes}")
            endif()
            set_property(GLOBAL PROPERTY "SUSHISYCL_EXPANDED_${list}" "${names}")
        endif()
    endif()
    set(${out} "${names}" PARENT_SCOPE)
endfunction()

# add_sycl_to_target(TARGET <target> [SOURCES <file>... [PRECOMPILED_FROM <donor>]])
#   Compiles SOURCES, or every source of <target>, through sushisycl++ for the targets in
#   SUSHISYCL_TARGETS, a list such as "nvidia_gpu_sm_86;host" or "this-machine", and links the
#   runtime. It may be called more than once for a target, with other SOURCES.
#   target_precompile_headers(<target> PRIVATE <sycl/sycl.hpp>) serves every source of a target
#   given without SOURCES. SOURCES read the header such a target precompiles, <donor>, which
#   compiles with the same options and definitions as they do.
function(add_sycl_to_target)
    cmake_parse_arguments(ARG "" "TARGET;PRECOMPILED_FROM" "SOURCES" ${ARGN})
    if(NOT ARG_TARGET OR ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "add_sycl_to_target(): TARGET, SOURCES and PRECOMPILED_FROM only.")
    endif()
    if(NOT SUSHISYCL_TARGETS)
        message(FATAL_ERROR
            "add_sycl_to_target(${ARG_TARGET}): set SUSHISYCL_TARGETS to the devices to compile "
            "for, such as \"this-machine\" or \"nvidia_gpu_sm_86;host\".")
    endif()
    sushisycl_expand_targets(targets ${SUSHISYCL_TARGETS})
    get_target_property(driver SushiSYCL::Compiler LOCATION)
    set(sources "")
    if(ARG_SOURCES)
        set(sources SOURCES ${ARG_SOURCES})
    endif()
    if(ARG_PRECOMPILED_FROM)
        list(APPEND sources PRECOMPILED_FROM ${ARG_PRECOMPILED_FROM})
    endif()
    sushisycl_launch_compiler(${ARG_TARGET}
        DRIVER "${driver}"
        FRONT_END "${SUSHISYCL_FRONT_END}"
        TARGETS ${targets}
        ${sources})
    target_link_libraries(${ARG_TARGET} PRIVATE SushiSYCL::SushiSYCL)
endfunction()
