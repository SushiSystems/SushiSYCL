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
# build type (sushi_pin_abi() in SushiBuild); the consumer takes the same, with the function's map
# of a Debug build to Release packages. `sy test --package` installs the tree it just built, a Debug
# install under the default type, which has to serve that consumer too.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release RelWithDebInfo MinSizeRel None "")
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

# A product that ships the library ships its licence, which it takes from the package.
cmake_path(SET package_root NORMALIZE "${SushiSYCL_DIR}/../../..")
if(NOT EXISTS "${package_root}/share/licenses/sushisycl/sushisycl/LICENSE.TXT")
    message(FATAL_ERROR "The package in ${package_root} carries no licence.")
endif()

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
    # A source has one set of properties in every target of its folder, so the one that borrows a
    # header is a file of its own.
    set(lent_source "${CMAKE_CURRENT_BINARY_DIR}/lent_consumer.cpp")
    configure_file(precompiled_consumer.cpp "${lent_source}" COPYONLY)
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

        # One source of a target reads the header another one precompiles for kernels.
        set(lent sushisycl_lent_consumer_cxx${mode})
        add_consumer(${lent} ${mode}
            "${lent_source}" "Medium_Package.LendsAPrecompiledHeaderToASourceInCxx${mode}")
        target_sources(${lent} PRIVATE host_part.cpp)
        target_precompile_headers(${lent} PRIVATE <vector>)
        add_sycl_to_target(TARGET ${lent}
            SOURCES "${lent_source}" PRECOMPILED_FROM ${owner})
        target_compile_definitions(${lent} PRIVATE CONSUMER_HAS_READ_SYCL)

        # Its host source takes the header the target precompiles, and its kernels do without.
        set(mixed sushisycl_mixed_consumer_cxx${mode})
        add_consumer(${mixed} ${mode}
            kernel_consumer.cpp "Medium_Package.MixesKernelsWithAHostHeaderInCxx${mode}")
        target_sources(${mixed} PRIVATE host_part.cpp)
        target_precompile_headers(${mixed} PRIVATE <vector>)
        add_sycl_to_target(TARGET ${mixed} SOURCES kernel_consumer.cpp)

        # A second call adds a source to those of the first and no second launcher.
        set(growing sushisycl_growing_consumer_cxx${mode})
        add_consumer(${growing} ${mode}
            kernel_consumer.cpp "Medium_Package.TakesKernelsFromTwoCallsInCxx${mode}")
        target_sources(${growing} PRIVATE second_kernel.cpp)
        add_sycl_to_target(TARGET ${growing} SOURCES kernel_consumer.cpp)
        get_target_property(launcher_of_one_call ${growing} CXX_COMPILER_LAUNCHER)
        add_sycl_to_target(TARGET ${growing} SOURCES second_kernel.cpp)
        get_target_property(launcher_of_two_calls ${growing} CXX_COMPILER_LAUNCHER)
        if(NOT "${launcher_of_one_call}" STREQUAL "${launcher_of_two_calls}")
            message(FATAL_ERROR "A second add_sycl_to_target() changed the launcher of ${growing}: "
                "${launcher_of_two_calls}")
        endif()

        # A launcher of whole compiles stands in for the tree's; any other one keeps the compiler.
        set(launched sushisycl_launched_consumer_cxx${mode})
        add_library(${launched} OBJECT EXCLUDE_FROM_ALL host_part.cpp)
        set(SUSHISYCL_DRIVER_LAUNCHER gate --takes-the-cache --)
        set(tree_launcher "${CMAKE_CXX_COMPILER_LAUNCHER}")
        set(CMAKE_CXX_COMPILER_LAUNCHER gate --)
        foreach(own IN ITEMS "gate;--" ccache)
            set_target_properties(${launched} PROPERTIES
                CXX_COMPILER_LAUNCHER "${own}" SUSHISYCL_LAUNCHER "")
            add_sycl_to_target(TARGET ${launched})
            get_target_property(launcher ${launched} CXX_COMPILER_LAUNCHER)
            set(handed_on "")
            if(own STREQUAL "ccache")
                set(handed_on "--passthrough-launcher;ccache;")
            endif()
            if(NOT "${launcher}" MATCHES "^gate;--takes-the-cache;--;[^;]*sushisycl[+][+].*;${handed_on}--launch$"
               OR "${launcher}" MATCHES "--passthrough-launcher;gate")
                message(FATAL_ERROR "${launched} does not run its driver behind the gate: "
                    "${launcher}")
            endif()
        endforeach()
        unset(SUSHISYCL_DRIVER_LAUNCHER)
        set(CMAKE_CXX_COMPILER_LAUNCHER "${tree_launcher}")
    endforeach()

    # add_word_consumer(<word> <test>)
    #   Compiles a program for the targets <word> stands for and registers <test>, which runs it on
    #   the default device. Its compile line holds the names of architectures and not the word.
    function(add_word_consumer word test)
        set(SUSHISYCL_TARGETS ${word})
        string(MAKE_C_IDENTIFIER "sushisycl_${word}_consumer" program)
        set(source "${CMAKE_CURRENT_BINARY_DIR}/${program}.cpp")
        configure_file(machine_consumer.cpp "${source}" COPYONLY)
        add_consumer(${program} 17 "${source}" ${test})
        add_sycl_to_target(TARGET ${program})
        get_target_property(options ${program} COMPILE_OPTIONS)
        if("${options}" MATCHES "${word}" OR NOT "${options}" MATCHES "-fsycl-targets=host")
            message(FATAL_ERROR "${program} is compiled with '${options}'.")
        endif()
    endfunction()

    add_word_consumer(this-machine Medium_Package.RunsOnTheMachineItWasCompiledOn)

    # Code for every GPU needs the tools of both vendors, which the settings of the driver name.
    file(STRINGS "${package_root}/bin/sushisycl.toml" vendor_tools REGEX "^(nvidia|amd)_tools = '.+'")
    list(LENGTH vendor_tools vendor_count)
    if(vendor_count EQUAL 2)
        add_word_consumer(any-machine Medium_Package.RunsWhenCompiledForAnyMachine)
    endif()
endif()
