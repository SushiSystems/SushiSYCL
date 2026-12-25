# SushiSYCLCompile.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Compiles sources that hold kernels through sushisycl++. The build tree includes this file, and the
# installed package carries it, so a consumer's sources and SushiSYCL's own tests compile alike.

# Puts <driver> before the compiler of <target> once, with <front_end> unless it is empty. The
# property SUSHISYCL_LAUNCHER of the target keeps what was put there.
function(sushisycl_put_launcher_before target driver front_end)
    set(launcher "${driver}")
    if(front_end)
        list(APPEND launcher --front-end "${front_end}")
    endif()
    get_target_property(present ${target} SUSHISYCL_LAUNCHER)
    if(present)
        if(NOT "${present}" STREQUAL "${launcher}")
            message(FATAL_ERROR
                "The target '${target}' already compiles through '${present}' and cannot take "
                "'${launcher}' too.")
        endif()
        return()
    endif()
    set_target_properties(${target} PROPERTIES SUSHISYCL_LAUNCHER "${launcher}")
    get_target_property(own_launcher ${target} CXX_COMPILER_LAUNCHER)
    if(own_launcher)
        foreach(word IN LISTS own_launcher)
            list(APPEND launcher --passthrough-launcher "${word}")
        endforeach()
    endif()
    list(APPEND launcher --launch)
    set_target_properties(${target} PROPERTIES CXX_COMPILER_LAUNCHER "${launcher}")
endfunction()

# sushisycl_launch_compiler(<target> DRIVER <path> TARGETS <name>... [FRONT_END <clang++>]
#                           [SOURCES <file>...])
#   Puts sushisycl++ before the compiler of <target> and asks for SYCL on SOURCES, or on every
#   source without them. A launcher the target had, such as ccache, keeps the lines without SYCL.
#   Without SOURCES the header <target> precompiles is written for every pass. SOURCES read no
#   precompiled header, because that of <target> is written without SYCL. More calls for one
#   <target> add SOURCES to it and leave its launcher as the first one made it.
function(sushisycl_launch_compiler target)
    cmake_parse_arguments(ARG "" "DRIVER;FRONT_END" "TARGETS;SOURCES" ${ARGN})
    if(NOT ARG_DRIVER OR NOT ARG_TARGETS OR ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "sushisycl_launch_compiler(${target}): DRIVER and TARGETS are required.")
    endif()
    sushisycl_put_launcher_before(${target} "${ARG_DRIVER}" "${ARG_FRONT_END}")

    list(JOIN ARG_TARGETS "," targets)
    set(options -fsycl "-fsycl-targets=${targets}")
    if(ARG_SOURCES)
        set_property(SOURCE ${ARG_SOURCES} TARGET_DIRECTORY ${target}
            APPEND PROPERTY COMPILE_OPTIONS ${options})
        set_property(SOURCE ${ARG_SOURCES} TARGET_DIRECTORY ${target}
            PROPERTY SKIP_PRECOMPILE_HEADERS ON)
    else()
        target_compile_options(${target} PRIVATE ${options})
    endif()
endfunction()
