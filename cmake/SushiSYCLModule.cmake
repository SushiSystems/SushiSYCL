# SushiSYCLModule.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# One function declares a module. A module is a target carrying its include root and those of the
# modules it depends on, and each of its headers is compiled alone. The sources of a public module
# are recorded for the library cmake/SushiSYCLLibrary.cmake composes. An INTERNAL module, whose
# headers no consumer sees, is a static library of its own. The runtime library links those its
# modules depend on; the programs of this tree and its tests link the ones they use.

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

# Refuses a source named for one platform that lacks that platform's guard. Every source is compiled
# on both platforms, and a linker takes the first of two equal functions without a word.
function(sushisycl_check_platform_sources module)
    foreach(source IN LISTS ARGN)
        if(source MATCHES "_linux\\.cpp$")
            set(macro "__linux__")
        elseif(source MATCHES "_windows\\.cpp$")
            set(macro "_WIN32")
        else()
            continue()
        endif()
        set(path "${CMAKE_CURRENT_SOURCE_DIR}/source/${source}")
        # An edit of the source runs the configure step, and with it this check, again.
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
        file(STRINGS "${path}" guard REGEX "^#if defined\\(${macro}\\)"
             LIMIT_COUNT 1)
        if(NOT guard)
            message(FATAL_ERROR
                "sushisycl_add_module(${module}): ${source} needs '#if defined(${macro})' around "
                "its code.")
        endif()
    endforeach()
endfunction()

# Declares the target of an INTERNAL module that has sources, as a static library that exports
# nothing from the library or the program that links it.
function(sushisycl_add_internal_library target)
    list(TRANSFORM ARGN PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/source/" OUTPUT_VARIABLE sources)
    add_library(${target} STATIC ${sources})
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/source")
    sushisycl_apply_build_policy(${target})
    set_target_properties(${target} PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON)
endfunction()

# Records an internal module a public one depends on, so that the runtime library links it.
function(sushisycl_record_internal_dependency dependency)
    get_target_property(is_internal sushisycl_module_${dependency} SUSHISYCL_INTERNAL)
    if(is_internal)
        set_property(GLOBAL APPEND PROPERTY SUSHISYCL_INTERNAL_LIBRARIES
            sushisycl_module_${dependency})
    endif()
endfunction()

# sushisycl_add_module(NAME <module> TIER <tier> [INTERNAL] [HEADER_ONLY]
#                     [SOURCES <file under source/>...] [DEPENDS <module>...]
#                     [PRIVATE_DEPENDS <module>...])
function(sushisycl_add_module)
    cmake_parse_arguments(ARG "INTERNAL;HEADER_ONLY" "NAME;TIER" "SOURCES;DEPENDS;PRIVATE_DEPENDS" ${ARGN})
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
    set(scope INTERFACE)
    sushisycl_check_platform_sources("${ARG_NAME}" ${ARG_SOURCES})

    if(ARG_INTERNAL AND ARG_SOURCES)
        sushisycl_add_internal_library(${target} ${ARG_SOURCES})
        set(scope PUBLIC)
    else()
        add_library(${target} INTERFACE)
    endif()
    target_include_directories(${target} ${scope} "$<BUILD_INTERFACE:${include_root}>")
    set(is_in_library FALSE)
    if(NOT ARG_INTERNAL AND ARG_SOURCES)
        set(is_in_library TRUE)
    endif()
    set_target_properties(${target} PROPERTIES
        SUSHISYCL_INTERNAL ${ARG_INTERNAL}
        SUSHISYCL_IN_RUNTIME_LIBRARY ${is_in_library})
    foreach(dependency IN LISTS ARG_DEPENDS)
        sushisycl_check_module_edge("${ARG_NAME}" "${dependency}")
        target_link_libraries(${target} ${scope} "sushisycl_module_${dependency}")
    endforeach()
    # The library compiles its sources with every include root, so a private edge between two public
    # modules is only checked; the static library of an internal one needs it.
    foreach(dependency IN LISTS ARG_PRIVATE_DEPENDS)
        sushisycl_check_module_edge("${ARG_NAME}" "${dependency}")
        if(ARG_INTERNAL)
            target_link_libraries(${target} PRIVATE "sushisycl_module_${dependency}")
        else()
            sushisycl_record_internal_dependency(${dependency})
        endif()
    endforeach()

    if(NOT ARG_INTERNAL)
        set_property(GLOBAL APPEND PROPERTY SUSHISYCL_INCLUDE_ROOTS "${include_root}")
        foreach(source IN LISTS ARG_SOURCES)
            set_property(GLOBAL APPEND PROPERTY SUSHISYCL_SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/source/${source}")
        endforeach()
        if(ARG_SOURCES)
            set_property(GLOBAL APPEND PROPERTY SUSHISYCL_SOURCE_ROOTS
                "${CMAKE_CURRENT_SOURCE_DIR}/source")
        endif()
    endif()

    sushisycl_add_header_check("${ARG_NAME}" "${include_root}")
endfunction()
