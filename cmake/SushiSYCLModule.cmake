# SushiSYCLModule.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# One function declares a module. A module is an INTERFACE target carrying its include root
# and those of the modules it depends on; its sources are recorded for the library targets that
# cmake/SushiSYCLLibrary.cmake composes, and each of its public headers is compiled alone.

include("${CMAKE_CURRENT_LIST_DIR}/SushiSYCLTiers.cmake")

# Refuses a dependency the tier table does not allow: one above its consumer, or one beside it
# that SUSHISYCL_SAME_TIER_EDGES does not list. An umbrella module includes its scope.
function(sushisycl_check_module_edge consumer dependency)
    sushisycl_module_tier("${dependency}" dependency_tier)
    if(dependency_tier STREQUAL "")
        message(FATAL_ERROR
            "sushisycl_add_module(${consumer}): depends on '${dependency}', which "
            "SUSHISYCL_MODULE_TIERS (cmake/SushiSYCLTiers.cmake) does not list.")
    endif()
    if(NOT TARGET sushisycl_module_${dependency})
        message(FATAL_ERROR
            "sushisycl_add_module(${consumer}): '${dependency}' is not declared yet; a "
            "dependency comes before its consumer in SUSHISYCL_MODULE_TIERS.")
    endif()
    if(consumer STREQUAL "umbrella")
        return()
    endif()
    sushisycl_module_tier("${consumer}" consumer_tier)
    list(FIND SUSHISYCL_TIER_ORDER "${consumer_tier}" consumer_index)
    list(FIND SUSHISYCL_TIER_ORDER "${dependency_tier}" dependency_index)
    if(dependency_index GREATER consumer_index)
        message(FATAL_ERROR
            "sushisycl_add_module(${consumer}): ${dependency} (${dependency_tier}) is above "
            "${consumer} (${consumer_tier}) in SUSHISYCL_TIER_ORDER.")
    endif()
    if(dependency_index EQUAL consumer_index)
        sushisycl_same_tier_edge_allowed("${consumer}" "${dependency}" allowed)
        if(NOT allowed)
            message(FATAL_ERROR
                "sushisycl_add_module(${consumer}): undeclared edge ${consumer} -> "
                "${dependency} inside the ${consumer_tier} tier. List it in "
                "SUSHISYCL_SAME_TIER_EDGES (cmake/SushiSYCLTiers.cmake) or move the "
                "shared code down a tier.")
        endif()
    endif()
endfunction()

# Compiles every public header of a module alone when SY_HEADER_CHECKS is ON, with its declared
# include roots only, so a header that forgot one of its own includes fails verification.
function(sushisycl_add_header_check module include_root)
    set(check "sushisycl_module_${module}_header_check")
    sushi_header_checks(
        TARGET ${check}
        INCLUDE_ROOT "${include_root}"
        OPTION SY_HEADER_CHECKS
        LINK "sushisycl_module_${module}")
    if(TARGET ${check})
        sushisycl_apply_build_policy(${check})
    endif()
endfunction()

# sushisycl_add_module(NAME <module> TIER <tier> [HEADER_ONLY]
#                     [SOURCES <file under source/>...] [DEPENDS <module>...]
#                     [PRIVATE_DEPENDS <module>...])
function(sushisycl_add_module)
    cmake_parse_arguments(ARG "HEADER_ONLY" "NAME;TIER" "SOURCES;DEPENDS;PRIVATE_DEPENDS" ${ARGN})
    if("${ARG_NAME}" STREQUAL "" OR "${ARG_TIER}" STREQUAL "")
        message(FATAL_ERROR "sushisycl_add_module(): NAME and TIER are required.")
    endif()
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "sushisycl_add_module(${ARG_NAME}): unexpected '${ARG_UNPARSED_ARGUMENTS}'.")
    endif()
    sushisycl_module_tier("${ARG_NAME}" table_tier)
    if(NOT "${ARG_TIER}" STREQUAL "${table_tier}")
        message(FATAL_ERROR
            "sushisycl_add_module(${ARG_NAME}): declares TIER '${ARG_TIER}'; "
            "cmake/SushiSYCLTiers.cmake says '${table_tier}'.")
    endif()
    if(ARG_HEADER_ONLY AND ARG_SOURCES)
        message(FATAL_ERROR
            "sushisycl_add_module(${ARG_NAME}): HEADER_ONLY and SOURCES exclude each other.")
    endif()
    if(NOT ARG_HEADER_ONLY AND NOT ARG_SOURCES)
        message(FATAL_ERROR "sushisycl_add_module(${ARG_NAME}): no SOURCES; mark it HEADER_ONLY.")
    endif()
    if(ARG_HEADER_ONLY AND ARG_PRIVATE_DEPENDS)
        message(FATAL_ERROR
            "sushisycl_add_module(${ARG_NAME}): a HEADER_ONLY module has no PRIVATE_DEPENDS.")
    endif()

    set(target "sushisycl_module_${ARG_NAME}")
    set(include_root "${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_library(${target} INTERFACE)
    target_include_directories(${target} INTERFACE "$<BUILD_INTERFACE:${include_root}>")
    foreach(dependency IN LISTS ARG_DEPENDS)
        sushisycl_check_module_edge("${ARG_NAME}" "${dependency}")
        target_link_libraries(${target} INTERFACE "sushisycl_module_${dependency}")
    endforeach()
    # The library compiles every source with every include root; a private edge is only checked.
    foreach(dependency IN LISTS ARG_PRIVATE_DEPENDS)
        sushisycl_check_module_edge("${ARG_NAME}" "${dependency}")
    endforeach()
    set_property(GLOBAL APPEND PROPERTY SUSHISYCL_INCLUDE_ROOTS "${include_root}")

    foreach(source IN LISTS ARG_SOURCES)
        set_property(GLOBAL APPEND PROPERTY SUSHISYCL_SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/source/${source}")
    endforeach()
    if(ARG_SOURCES)
        set_property(GLOBAL APPEND PROPERTY SUSHISYCL_SOURCE_ROOTS
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
    endif()

    sushisycl_add_header_check("${ARG_NAME}" "${include_root}")
endfunction()
