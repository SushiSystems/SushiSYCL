# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

cmake_minimum_required(VERSION 3.29)

set(SY_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Locate sushicore's CMake module folder when configured outside CMakeDriver.
set(_sushisycl_has_sushibuild FALSE)
foreach(_dir IN LISTS CMAKE_MODULE_PATH)
    if(EXISTS "${_dir}/SushiBuild.cmake")
        set(_sushisycl_has_sushibuild TRUE)
        break()
    endif()
endforeach()
if(NOT _sushisycl_has_sushibuild)
    find_package(Python 3.11 QUIET COMPONENTS Interpreter)
    if(Python_Interpreter_FOUND)
        execute_process(
            COMMAND "${Python_EXECUTABLE}" -c
                    "import sushicore.cmake_modules as m; print(m.K_CMAKE_MODULES.as_posix())"
            OUTPUT_VARIABLE _sushicore_cmake_dir
            RESULT_VARIABLE _sushicore_cmake_rc
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        if(_sushicore_cmake_rc EQUAL 0 AND EXISTS "${_sushicore_cmake_dir}/SushiBuild.cmake")
            list(APPEND CMAKE_MODULE_PATH "${_sushicore_cmake_dir}")
        endif()
    endif()
endif()

include(SushiBuild)
sushi_vcpkg_disable_applocal()
sushi_toolchain_bootstrap()

include("${SY_CMAKE_DIR}/SushiSYCLOptions.cmake")

project(SushiSYCL VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# No source is a C++ module, so no source is scanned for one before it compiles.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

sushi_build_policy()
sushi_pin_abi()
include("${SY_CMAKE_DIR}/SushiSYCLBuildPolicy.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLRuntimeFiles.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLDependencies.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLModule.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLPlugin.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLLibrary.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLCompile.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLKernels.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLInstall.cmake")
include("${SY_CMAKE_DIR}/SushiSYCLTests.cmake")

add_subdirectory(modules)
sushisycl_compose_library()

# The clang++ that compiles the tests and benchmarks with kernels; empty when none can.
if(SY_BUILD_APPLICATIONS OR SY_BUILD_TESTS)
    sushisycl_find_front_end(SUSHISYCL_KERNEL_FRONT_END)
    if(SUSHISYCL_KERNEL_FRONT_END)
        sushisycl_reads_headers_for_spirv(
            "${SUSHISYCL_KERNEL_FRONT_END}" SUSHISYCL_CHECKS_SPIRV)
    endif()
endif()

if(SY_BUILD_APPLICATIONS)
    add_subdirectory(applications)
endif()

if(SY_INSTALL)
    sushisycl_install_package()
    if(PROJECT_IS_TOP_LEVEL)
        include("${SY_CMAKE_DIR}/SushiSYCLPackaging.cmake")
    endif()
endif()

if(SY_BUILD_TESTS)
    add_subdirectory(tests)
endif()
