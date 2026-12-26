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

# Warns when <front_end> checks itself while it compiles, as intel/llvm's nightly builds do. Page
# COMPILE_SPEED of the COMPILATION design holds what those checks cost.
function(sushisycl_warn_about_slow_front_end front_end)
    execute_process(
        COMMAND "${front_end}" --version
        OUTPUT_VARIABLE version
        ERROR_QUIET)
    if(version MATCHES "Build config:[^\n]*\\+assertions")
        message(WARNING
            "${front_end} is built with LLVM's assertions, which make every compile with kernels "
            "slower. Name a released clang++ with -DSY_FRONT_END=<clang++>.")
    endif()
endfunction()

# Sets <out> to the clang++ that compiles kernels: SY_FRONT_END, else the compiler of the tree when
# it is new enough, else an empty string.
function(sushisycl_find_front_end out)
    set(front_end "")
    get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(is_multi_config OR NOT SY_BUILD_APPLICATIONS)
        message(STATUS
            "Kernels of this tree: off, they need the applications and a one-type generator")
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
        message(STATUS "Kernels of this tree: compiled by ${front_end} (clang ${version})")
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
           AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
           AND NOT CMAKE_CXX_COMPILER_VERSION VERSION_LESS SUSHISYCL_FRONT_END_MINIMUM)
        set(front_end "${CMAKE_CXX_COMPILER}")
        message(STATUS "Kernels of this tree: compiled by the compiler of the tree")
    else()
        message(STATUS
            "Kernels of this tree: off, they need clang ${SUSHISYCL_FRONT_END_MINIMUM}; name one "
            "with -DSY_FRONT_END=<clang++>")
    endif()
    if(front_end)
        sushisycl_warn_about_slow_front_end("${front_end}")
    endif()
    set(${out} "${front_end}" PARENT_SCOPE)
endfunction()

# Sets <out> to whether a device pass of <front_end> for SPIR-V reads the headers of this host. It
# needs the host's std::size_t. On Windows LLVM's own clang gives it another type, Intel's does not.
function(sushisycl_reads_headers_for_spirv front_end out)
    set(reads TRUE)
    if(WIN32)
        set(source "${PROJECT_BINARY_DIR}/size_type_for_spirv.cpp")
        file(CONFIGURE OUTPUT "${source}"
            CONTENT "static_assert(__is_same(__SIZE_TYPE__, unsigned long long));\n")
        execute_process(
            COMMAND "${front_end}" -cc1 -triple spir64-unknown-unknown
                -aux-triple x86_64-pc-windows-msvc -fsycl-is-device -std=c++17 -fsyntax-only
                "${source}"
            RESULT_VARIABLE result
            OUTPUT_QUIET ERROR_QUIET)
        if(NOT result EQUAL 0)
            set(reads FALSE)
            message(STATUS
                "Device checks for spir64: off, ${front_end} gives std::size_t another type there "
                "than the headers of Windows")
        endif()
    endif()
    set(${out} ${reads} PARENT_SCOPE)
endfunction()

# Writes <file>, the sushisycl.toml of a sushisycl++. <plugins> is the folder of the runtime's plugins,
# absolute or seen from the folder of the program.
function(sushisycl_write_driver_settings file plugins)
    file(CONFIGURE OUTPUT "${file}" CONTENT
"# Read by sushisycl++ in the folder it lies in; the variables SY_FRONT_END, SY_NVIDIA_TOOLS,
# SY_AMD_TOOLS and SY_PLUGINS come before it.
format_version = 1
front_end = '@SY_FRONT_END@'
nvidia_tools = '@SY_NVIDIA_TOOLS@'
amd_tools = '@SY_AMD_TOOLS@'
plugins = '@plugins@'
" @ONLY)
endfunction()

# Sets <out> to the path of the sushisycl++ this tree builds.
function(sushisycl_driver_path out)
    set(${out} "${SUSHISYCL_DRIVER_FOLDER}/sushisycl++${CMAKE_EXECUTABLE_SUFFIX}" PARENT_SCOPE)
endfunction()

# sushisycl_compile_kernels(<target> FRONT_END <clang++> TARGETS <name>...)
#   Compiles every source of <target> through sushisycl++ for the named targets.
function(sushisycl_compile_kernels target)
    cmake_parse_arguments(ARG "" "FRONT_END" "TARGETS" ${ARGN})
    if("${ARG_FRONT_END}" STREQUAL "" OR NOT ARG_TARGETS OR ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "sushisycl_compile_kernels(${target}): FRONT_END and TARGETS only.")
    endif()
    sushisycl_driver_path(driver)
    sushi_build_gate(SUSHISYCL_DRIVER_LAUNCHER CACHE_OPTION --passthrough-launcher)
    sushisycl_launch_compiler(${target}
        DRIVER "${driver}" FRONT_END "${ARG_FRONT_END}" TARGETS ${ARG_TARGETS})

    # The last one is the source CMake generates for the header a target precompiles, if it does.
    get_target_property(sources ${target} SOURCES)
    set_property(SOURCE ${sources}
        "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir/cmake_pch.hxx.cxx"
        APPEND PROPERTY OBJECT_DEPENDS "${driver}")
    add_dependencies(${target} sushisycl_cxx)
endfunction()

# Sets <out> to the targets sources of this tree are compiled for: the host, and with ON_GPUS
# those of SY_GPU_TARGETS too.
function(sushisycl_kernel_targets out)
    cmake_parse_arguments(ARG "ON_GPUS" "" "" ${ARGN})
    set(targets host)
    if(ARG_ON_GPUS)
        list(APPEND targets ${SY_GPU_TARGETS})
    endif()
    set(${out} "${targets}" PARENT_SCOPE)
endfunction()

# sushisycl_add_kernel_objects(<name> <out> [ON_GPUS] SOURCES <file>... [LINK <target>...]
#                              [MODES <17|26>...])
#   Compiles sources that hold kernels once as C++17 and once as C++26, or in the MODES alone, as
#   the object libraries <name>_cxx17 and <name>_cxx26, and sets <out> to them. Each knows its mode
#   as SY_LANGUAGE_NAME, InCxx17 or InCxx26. ON_GPUS adds the targets of SY_GPU_TARGETS, whose
#   images the program registers with the runtime library. Needs SUSHISYCL_KERNEL_FRONT_END.
function(sushisycl_add_kernel_objects name out)
    cmake_parse_arguments(ARG "ON_GPUS" "" "SOURCES;LINK;MODES" ${ARGN})
    if(NOT ARG_MODES)
        set(ARG_MODES 17 26)
    endif()
    set(on_gpus "")
    if(ARG_ON_GPUS)
        set(on_gpus ON_GPUS)
    endif()
    sushisycl_kernel_targets(targets ${on_gpus})
    set(libraries "")
    foreach(mode IN LISTS ARG_MODES)
        set(library "${name}_cxx${mode}")
        add_library(${library} OBJECT ${ARG_SOURCES})
        set_target_properties(${library} PROPERTIES CXX_STANDARD ${mode})
        target_link_libraries(${library} PRIVATE ${ARG_LINK})
        target_include_directories(${library} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/tests")
        target_compile_definitions(${library} PRIVATE SY_LANGUAGE_NAME=InCxx${mode})
        sushisycl_apply_build_policy(${library})
        sushisycl_compile_kernels(${library}
            FRONT_END "${SUSHISYCL_KERNEL_FRONT_END}" TARGETS ${targets})
        list(APPEND libraries ${library})
    endforeach()
    set(${out} "${libraries}" PARENT_SCOPE)
endfunction()

# sushisycl_add_device_checks(<name> TARGETS <target>... SOURCES <file>... LINK <module target>...)
#   Lets the device pass of each target check SOURCES in C++17 and in C++26, as part of the build.
#   The passes write no code, so they need the tools of no vendor. spir64 is left out where
#   SUSHISYCL_CHECKS_SPIRV is false.
function(sushisycl_add_device_checks name)
    cmake_parse_arguments(ARG "" "" "TARGETS;SOURCES;LINK" ${ARGN})
    if(NOT ARG_TARGETS OR NOT ARG_SOURCES OR NOT ARG_LINK OR ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "sushisycl_add_device_checks(${name}): TARGETS, SOURCES and LINK only.")
    endif()
    if(NOT SUSHISYCL_KERNEL_FRONT_END)
        return()
    endif()
    if(NOT SUSHISYCL_CHECKS_SPIRV)
        list(REMOVE_ITEM ARG_TARGETS spir64)
    endif()
    if(NOT ARG_TARGETS)
        return()
    endif()
    # The checks see the include roots of a target that links the modules.
    set(usage "${name}_usage")
    add_library(${usage} INTERFACE)
    target_link_libraries(${usage} INTERFACE ${ARG_LINK})
    set(roots "$<TARGET_PROPERTY:${usage},INTERFACE_INCLUDE_DIRECTORIES>")

    sushisycl_driver_path(driver)
    list(JOIN ARG_TARGETS "," targets)
    set(stamps "")
    foreach(source IN LISTS ARG_SOURCES)
        get_filename_component(stem "${source}" NAME_WE)
        foreach(mode IN ITEMS 17 26)
            set(stamp "${CMAKE_CURRENT_BINARY_DIR}/${name}/${stem}_cxx${mode}.stamp")
            add_custom_command(
                OUTPUT "${stamp}"
                COMMAND "${driver}" --front-end "${SUSHISYCL_KERNEL_FRONT_END}"
                    -fsycl "-fsycl-targets=${targets}" -fsyntax-only -std=c++${mode} -Wall -Wextra
                    "-I$<JOIN:${roots},;-I>" "-I${PROJECT_SOURCE_DIR}/tests/device"
                    -MD -MT "${stamp}" -MF "${stamp}.d" "${CMAKE_CURRENT_SOURCE_DIR}/${source}"
                COMMAND ${CMAKE_COMMAND} -E touch "${stamp}"
                DEPENDS sushisycl_cxx "${CMAKE_CURRENT_SOURCE_DIR}/${source}"
                DEPFILE "${stamp}.d"
                COMMENT "Checking ${source} for ${targets} in C++${mode}"
                COMMAND_EXPAND_LISTS
                VERBATIM)
            list(APPEND stamps "${stamp}")
        endforeach()
    endforeach()
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${name}")
    add_custom_target(${name} ALL DEPENDS ${stamps})
endfunction()
