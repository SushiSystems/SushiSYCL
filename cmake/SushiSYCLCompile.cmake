# SushiSYCLCompile.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Compiles sources that hold kernels through sushisycl++. The build tree includes this file, and the
# installed package carries it, so a consumer's sources and SushiSYCL's own tests compile alike.

# Puts <driver> before the compiler of <target> once, with <front_end> unless it is empty. The
# property SUSHISYCL_LAUNCHER of the target keeps what was put there. The words of
# SUSHISYCL_DRIVER_LAUNCHER come before the driver and so run every pass of a source as one command,
# which a gate that measures memory needs; they stand in for CMAKE_CXX_COMPILER_LAUNCHER. Any other
# launcher of the target stays before the compiler of the lines without SYCL.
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
    if(SUSHISYCL_DRIVER_LAUNCHER AND "${own_launcher}" STREQUAL "${CMAKE_CXX_COMPILER_LAUNCHER}")
        set(own_launcher "")
    endif()
    if(own_launcher)
        foreach(word IN LISTS own_launcher)
            list(APPEND launcher --passthrough-launcher "${word}")
        endforeach()
    endif()
    list(APPEND launcher --launch)
    list(PREPEND launcher ${SUSHISYCL_DRIVER_LAUNCHER})
    set_target_properties(${target} PROPERTIES CXX_COMPILER_LAUNCHER "${launcher}")
endfunction()

# Gives <sources> of <target> the header <donor> precompiles for each target in <options>, the SYCL
# options of those sources. CMake states no path of a precompiled header, so it is spelled here as
# its generators for one configuration write it. The property SUSHISYCL_KERNEL_HEADER of <target>
# keeps the option, since a source has one set of properties in all targets of its folder.
function(sushisycl_read_header_of donor target sources options)
    get_property(has_many_configurations GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(has_many_configurations)
        message(FATAL_ERROR
            "'${target}' takes the precompiled header of '${donor}', which needs a generator of "
            "one configuration, such as Ninja.")
    endif()
    get_target_property(donor_options ${donor} COMPILE_OPTIONS)
    foreach(option IN LISTS options)
        if(NOT "${option}" IN_LIST donor_options)
            message(FATAL_ERROR
                "'${donor}' does not compile every source with ${option}, so its precompiled "
                "header serves no kernel of '${target}'.")
        endif()
    endforeach()
    get_target_property(folder ${donor} BINARY_DIR)
    set(header "${folder}/CMakeFiles/${donor}.dir/cmake_pch.hxx.pch")
    get_target_property(present ${target} SUSHISYCL_KERNEL_HEADER)
    if(present AND NOT "${present}" STREQUAL "-include-pch;${header}")
        message(FATAL_ERROR
            "'${target}' already gives its kernels another precompiled header than that of "
            "'${donor}'.")
    endif()
    set_target_properties(${target} PROPERTIES SUSHISYCL_KERNEL_HEADER "-include-pch;${header}")
    set_property(SOURCE ${sources} TARGET_DIRECTORY ${target}
        APPEND PROPERTY COMPILE_OPTIONS "$<TARGET_PROPERTY:SUSHISYCL_KERNEL_HEADER>")
    set_property(SOURCE ${sources} TARGET_DIRECTORY ${target}
        APPEND PROPERTY OBJECT_DEPENDS "${header}")
    add_dependencies(${target} ${donor})
endfunction()

# sushisycl_launch_compiler(<target> DRIVER <path> TARGETS <name>... [FRONT_END <clang++>]
#                           [SOURCES <file>... [PRECOMPILED_FROM <donor>]])
#   Puts sushisycl++ before the compiler of <target> and asks for SYCL on SOURCES, or on every
#   source without them. A launcher the target had, such as ccache, keeps the lines without SYCL,
#   and SUSHISYCL_DRIVER_LAUNCHER names one that runs the driver itself in place of the tree's.
#   Without SOURCES the header <target> precompiles is written for every pass. That of a target
#   with SOURCES is written without SYCL, so they read the one of <donor>, a target compiled with
#   SYCL as a whole, or none. More calls for one <target> add SOURCES to it and leave its launcher
#   as the first one made it.
function(sushisycl_launch_compiler target)
    cmake_parse_arguments(ARG "" "DRIVER;FRONT_END;PRECOMPILED_FROM" "TARGETS;SOURCES" ${ARGN})
    if(NOT ARG_DRIVER OR NOT ARG_TARGETS OR ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "sushisycl_launch_compiler(${target}): DRIVER and TARGETS are required.")
    endif()
    if(ARG_PRECOMPILED_FROM AND NOT ARG_SOURCES)
        message(FATAL_ERROR
            "sushisycl_launch_compiler(${target}): PRECOMPILED_FROM needs SOURCES. A target whose "
            "sources are all compiled with SYCL takes a header with target_precompile_headers().")
    endif()
    foreach(word IN ITEMS this-machine any-machine)
        if(word IN_LIST ARG_TARGETS)
            message(FATAL_ERROR
                "sushisycl_launch_compiler(${target}): '${word}' stands for other names on another "
                "machine, and a compiler cache tells lines apart by their text. Name what "
                "sushisycl++ --expand-targets prints for it.")
        endif()
    endforeach()
    sushisycl_put_launcher_before(${target} "${ARG_DRIVER}" "${ARG_FRONT_END}")

    list(JOIN ARG_TARGETS "," targets)
    set(options -fsycl "-fsycl-targets=${targets}")
    if(ARG_SOURCES)
        set_property(SOURCE ${ARG_SOURCES} TARGET_DIRECTORY ${target}
            APPEND PROPERTY COMPILE_OPTIONS ${options})
        set_property(SOURCE ${ARG_SOURCES} TARGET_DIRECTORY ${target}
            PROPERTY SKIP_PRECOMPILE_HEADERS ON)
        if(ARG_PRECOMPILED_FROM)
            sushisycl_read_header_of(${ARG_PRECOMPILED_FROM} ${target} "${ARG_SOURCES}"
                "${options}")
        endif()
    else()
        target_compile_options(${target} PRIVATE ${options})
    endif()
endfunction()
