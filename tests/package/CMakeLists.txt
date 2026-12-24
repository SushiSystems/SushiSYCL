# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

cmake_minimum_required(VERSION 3.29)

# An out-of-tree consumer of an INSTALLED SushiSYCL: find_package and nothing else. It builds one
# program per language mode against SushiSYCL::SushiSYCL and registers each as a test. `sy test
# --package` installs the build tree, builds this project against the install and runs the tests.

project(SushiSYCLPackageConsumer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
# consumer.cpp imports no C++ module, and not every clang ships the scanner that looks for one.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# The installed library is built under the release C runtime and no iterator checking in every
# build type (sushi_pin_abi() in SushiBuild); the consumer takes the same. `sy test
# --package` installs the tree it just built, which is a Debug install under the default type, so
# Debug closes the list: the Release imports win when the install has them, the Debug one otherwise.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release RelWithDebInfo MinSizeRel None "" Debug)
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
    add_compile_definitions("$<$<COMPILE_LANGUAGE:CXX>:_ITERATOR_DEBUG_LEVEL=0>")
endif()

# The version is the one this tree builds, so the test follows each release without an edit.
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../../CMakeLists.txt" project_line
    REGEX "^project[(]SushiSYCL VERSION [0-9.]+")
string(REGEX MATCH "[0-9]+[.][0-9]+[.][0-9]+" expected_version "${project_line}")
find_package(SushiSYCL ${expected_version} EXACT REQUIRED)

# A consumer inherits no warning, sanitizer or policy target of SushiSYCL's own tree.
get_target_property(options SushiSYCL::SushiSYCL INTERFACE_COMPILE_OPTIONS)
get_target_property(links SushiSYCL::SushiSYCL INTERFACE_LINK_LIBRARIES)
foreach(leak IN ITEMS -Werror -fsanitize /WX sushisycl_warnings sushisycl_sanitizers)
    if("${options};${links}" MATCHES "${leak}")
        message(FATAL_ERROR "SushiSYCL::SushiSYCL hands its consumer '${leak}': "
            "${options};${links}")
    endif()
endforeach()

enable_testing()

# add_consumer(<program> <mode> <source> <test>)
#   Builds <source> in the language mode C++<mode> and registers <test>, which runs it. The program
#   loads the library from the install, as a program of a user does, so the runtime finds the
#   plugins and SushiLog beside the library; Windows needs that folder on PATH.
function(add_consumer program mode source test)
    add_executable(${program} ${source})
    set_target_properties(${program} PROPERTIES CXX_STANDARD ${mode})
    target_link_libraries(${program} PRIVATE SushiSYCL::SushiSYCL)
    target_compile_definitions(${program} PRIVATE CONSUMER_LANGUAGE_MODE=${mode})
    # It loads the installed library file, which a small test may not, so it is medium.
    add_test(NAME ${test} COMMAND ${program})
    set_tests_properties(${test} PROPERTIES LABELS medium TIMEOUT 300)
    if(WIN32)
        set_tests_properties(${test} PROPERTIES ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:SushiSYCL::SushiSYCL>")
    endif()
endfunction()

# The library is C++26 inside. The lowest and the highest mode of a consumer both link it.
foreach(mode IN ITEMS 17 26)
    add_consumer(sushisycl_consumer_cxx${mode} ${mode}
        consumer.cpp "Medium_Package.ReadsTheVersionFromCxx${mode}")
    target_compile_definitions(sushisycl_consumer_cxx${mode} PRIVATE
        CONSUMER_EXPECTED_VERSION="${expected_version}")
    add_consumer(sushisycl_sycl_consumer_cxx${mode} ${mode}
        sycl_consumer.cpp "Medium_Package.UsesTheSyclInterfaceFromCxx${mode}")
endforeach()

# With a front end the installed sushisycl++ compiles a kernel too.
if(TARGET SushiSYCL::Compiler AND SUSHISYCL_FRONT_END)
    set(SUSHISYCL_TARGETS host)
    foreach(mode IN ITEMS 17 26)
        add_consumer(sushisycl_kernel_consumer_cxx${mode} ${mode}
            kernel_consumer.cpp "Medium_Package.RunsAKernelFromCxx${mode}")
        add_sycl_to_target(TARGET sushisycl_kernel_consumer_cxx${mode})

        # The source includes no SYCL header, so it compiles only when it gets the precompiled one.
        set(owner sushisycl_precompiled_consumer_cxx${mode})
        add_consumer(${owner} ${mode}
            precompiled_consumer.cpp "Medium_Package.PrecompilesTheSyclHeaderInCxx${mode}")
        add_sycl_to_target(TARGET ${owner})
        target_compile_definitions(${owner} PRIVATE CONSUMER_HAS_READ_SYCL)
        target_precompile_headers(${owner} PRIVATE <sycl/sycl.hpp>)

        set(borrower sushisycl_borrowing_consumer_cxx${mode})
        add_consumer(${borrower} ${mode}
            precompiled_consumer.cpp "Medium_Package.SharesAPrecompiledHeaderInCxx${mode}")
        add_sycl_to_target(TARGET ${borrower})
        target_compile_definitions(${borrower} PRIVATE CONSUMER_HAS_READ_SYCL)
        target_precompile_headers(${borrower} REUSE_FROM ${owner})

        # Its host source takes the header the target precompiles, and its kernels do without.
        set(mixed sushisycl_mixed_consumer_cxx${mode})
        add_consumer(${mixed} ${mode}
            kernel_consumer.cpp "Medium_Package.MixesKernelsWithAHostHeaderInCxx${mode}")
        target_sources(${mixed} PRIVATE host_part.cpp)
        target_precompile_headers(${mixed} PRIVATE <vector>)
        add_sycl_to_target(TARGET ${mixed} SOURCES kernel_consumer.cpp)
    endforeach()
endif()
