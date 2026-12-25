# SushiSYCLAddToTarget.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The function a consumer of the installed package compiles its kernels with.

include("${CMAKE_CURRENT_LIST_DIR}/SushiSYCLCompile.cmake")

# add_sycl_to_target(TARGET <target> [SOURCES <file>... [PRECOMPILED_FROM <donor>]])
#   Compiles SOURCES, or every source of <target>, through sushisycl++ for the targets in
#   SUSHISYCL_TARGETS, a list such as "nvidia_gpu_sm_86;host", and links the runtime. It may be
#   called more than once for a target, with other SOURCES.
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
            "for, such as \"nvidia_gpu_sm_86;host\".")
    endif()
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
        TARGETS ${SUSHISYCL_TARGETS}
        ${sources})
    target_link_libraries(${ARG_TARGET} PRIVATE SushiSYCL::SushiSYCL)
endfunction()
