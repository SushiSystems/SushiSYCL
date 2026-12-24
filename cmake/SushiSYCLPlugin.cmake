# SushiSYCLPlugin.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# A plugin is the shared library through which the runtime loads one backend. The code of the
# backend is an INTERNAL module of the backend tier; the plugin links it and exports one function.
# Every plugin of the tree lies in SUSHISYCL_PLUGIN_FOLDER, beside the runtime library, where
# the runtime looks for them (docs/design/RUNTIME/README.md).

set(SUSHISYCL_PLUGIN_FOLDER "${PROJECT_BINARY_DIR}")

# sushisycl_add_plugin(MODULE <module> ENTRY <file under source/>)
#   Declares sushisycl_backend_<module>, whose ENTRY defines sushisycl_backend_entry(), and lists
#   it in the global property SUSHISYCL_PLUGINS.
function(sushisycl_add_plugin)
    cmake_parse_arguments(ARG "" "MODULE;ENTRY" "" ${ARGN})
    if(NOT ARG_MODULE OR NOT ARG_ENTRY OR ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "sushisycl_add_plugin(): MODULE and ENTRY, and nothing else.")
    endif()
    set(plugin "sushisycl_backend_${ARG_MODULE}")
    add_library(${plugin} MODULE "${CMAKE_CURRENT_SOURCE_DIR}/source/${ARG_ENTRY}")
    # The version module holds SUSHISYCL_API, which marks the exported function.
    target_link_libraries(${plugin} PRIVATE
        sushisycl_module_${ARG_MODULE} sushisycl_module_version)
    target_compile_definitions(${plugin} PRIVATE SUSHISYCL_EXPORTS)
    sushisycl_apply_build_policy(${plugin})
    set_target_properties(${plugin} PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        LIBRARY_OUTPUT_DIRECTORY "${SUSHISYCL_PLUGIN_FOLDER}")
    sushisycl_copy_runtime_files(${plugin})
    set_property(GLOBAL APPEND PROPERTY SUSHISYCL_PLUGINS ${plugin})
endfunction()

# Puts <program>, which loads the runtime library, beside that library and the plugins, so that every
# one of them starts with one copy of each and the runtime finds its backends there.
function(sushisycl_run_beside_the_runtime program)
    get_property(plugins GLOBAL PROPERTY SUSHISYCL_PLUGINS)
    set_target_properties(${program} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${SUSHISYCL_PLUGIN_FOLDER}")
    if(plugins)
        add_dependencies(${program} ${plugins})
    endif()
endfunction()
