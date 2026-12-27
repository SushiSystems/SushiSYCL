# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

cmake_minimum_required(VERSION 3.29)

# Builds the categories of Khronos's SYCL-CTS that SushiSYCL answers to against an INSTALLED
# SushiSYCL and registers each as a test on the host device. SY_GPU_TARGETS names GPUs, such as
# nvidia_gpu_sm_86; each category then runs once more on each vendor's GPU. `sy conformance`
# installs a tree, builds this project against the install and runs the tests.

project(SushiSYCLConformance LANGUAGES CXX)

set(SY_GPU_TARGETS "" CACHE STRING "GPU targets the categories run on besides the host device")

# The installed library has the release C runtime and no iterator checking in every build type.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release RelWithDebInfo MinSizeRel None "")
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
    add_compile_definitions("$<$<COMPILE_LANGUAGE:CXX>:_ITERATOR_DEBUG_LEVEL=0>")
endif()

find_package(SushiSYCL REQUIRED)
if(NOT COMMAND add_sycl_to_target)
    message(FATAL_ERROR "The installed SushiSYCL holds no sushisycl++. Build it with its "
        "applications, which `sy build` does without --lean.")
endif()
set(SUSHISYCL_TARGETS host ${SY_GPU_TARGETS})

set(categories
    accessor_basic accessor_generic accessor_placeholder buffer host_accessor local_accessor)

# The commit names the sources, so its hash checks them. SOURCE_SUBDIR names no folder of the suite,
# which leaves add_subdirectory() to the lines below: they first need the list of its categories.
find_package(Git REQUIRED)
include(FetchContent)
FetchContent_Declare(sycl_cts
    GIT_REPOSITORY https://github.com/KhronosGroup/SYCL-CTS.git
    GIT_TAG bf70e65a62460e945390eeb25c5a267425476831
    GIT_SUBMODULES vendor/Catch2 vendor/OpenCL-Headers
    GIT_CONFIG core.autocrlf=false
    UPDATE_DISCONNECTED TRUE
    PATCH_COMMAND "${GIT_EXECUTABLE}" apply "${CMAKE_CURRENT_LIST_DIR}/sycl_cts.patch"
    SOURCE_SUBDIR added_below)
FetchContent_MakeAvailable(sycl_cts)

# The suite reads the names of the categories it leaves out from a file.
file(GLOB left_out LIST_DIRECTORIES TRUE RELATIVE "${sycl_cts_SOURCE_DIR}/tests"
    "${sycl_cts_SOURCE_DIR}/tests/*")
list(REMOVE_ITEM left_out CMakeLists.txt common ${categories})
list(JOIN left_out "\n" left_out)
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/left_out.txt" CONTENT "${left_out}\n" @ONLY)

set(SYCL_IMPLEMENTATION SushiSYCL)
set(SYCL_IMPLEMENTATION_ADAPTER "${CMAKE_CURRENT_LIST_DIR}/AdaptSushiSYCL.cmake")
set(SYCL_CTS_EXCLUDE_TEST_CATEGORIES "${CMAKE_CURRENT_BINARY_DIR}/left_out.txt" CACHE FILEPATH
    "Categories of the suite this build leaves out" FORCE)
set(SYCL_CTS_ENABLE_DEPRECATED_FEATURES_TESTS OFF CACHE BOOL "SushiSYCL declares none" FORCE)
set(SYCL_CTS_ENABLE_OPENCL_INTEROP_TESTS OFF CACHE BOOL "SushiSYCL has no OpenCL backend" FORCE)
# SY_DEVICE_FILTER leaves a test one device, so any name will do.
set(SYCL_CTS_CTEST_DEVICE ".*" CACHE STRING "Device used when running with CTest" FORCE)
# OpenCL-Headers asks for a CMake older than 3.5, which CMake 4 refuses.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

enable_testing()
add_subdirectory("${sycl_cts_SOURCE_DIR}" "${sycl_cts_BINARY_DIR}")

include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/SushiSYCLGpuBackends.cmake")

# On Windows a program finds the installed library on PATH.
set(find_library "")
if(WIN32)
    set(find_library ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:SushiSYCL::SushiSYCL>")
endif()

foreach(category IN LISTS categories)
    set(program test_${category})
    set_tests_properties(${program} DIRECTORY "${sycl_cts_SOURCE_DIR}/tests/${category}" PROPERTIES
        ENVIRONMENT "SY_DEVICE_FILTER=host" ${find_library})

    set(vendors "")
    foreach(target IN LISTS SY_GPU_TARGETS)
        sushisycl_backend_of_target("${target}" vendor backend)
        if(vendor IN_LIST vendors)
            continue()
        endif()
        list(APPEND vendors ${vendor})
        add_test(NAME ${program}.${vendor}
            COMMAND ${program} --device ".*"
                --info-dump "${CMAKE_BINARY_DIR}/Testing/${program}.${vendor}.info")
        set_tests_properties(${program}.${vendor} PROPERTIES
            ENVIRONMENT "SY_DEVICE_FILTER=${backend}" ${find_library})
    endforeach()
endforeach()
