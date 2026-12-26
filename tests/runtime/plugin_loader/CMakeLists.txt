# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# sushisycl_add_test_plugin(<folder> <name> <source> [<definition>...])
#   Builds a plugin only these tests load, named as a real one, in a folder of its own.
function(sushisycl_add_test_plugin folder name source)
    set(target "sy_plugin_${folder}_${name}")
    add_library(${target} MODULE ${source})
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME "sushisycl_backend_${name}"
        CXX_VISIBILITY_PRESET hidden
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/plugins/${folder}")
    target_link_libraries(${target} PRIVATE
        sushisycl_module_backend_interface sushisycl_module_version)
    target_compile_definitions(${target} PRIVATE SUSHISYCL_EXPORTS ${ARGN})
    sushisycl_apply_build_policy(${target})
    set_property(GLOBAL APPEND PROPERTY SUSHISYCL_TEST_PLUGINS ${target})
endfunction()

sushisycl_add_test_plugin(usable second usable_plugin.cpp SY_PLUGIN_NAME="second")
sushisycl_add_test_plugin(usable first usable_plugin.cpp SY_PLUGIN_NAME="first")
sushisycl_add_test_plugin(outdated old outdated_plugin.cpp)
sushisycl_add_test_plugin(silent mute silent_plugin.cpp)
sushisycl_add_test_plugin(empty hollow empty_plugin.cpp)

sushisycl_add_module_tests(
    MODULE plugin_loader
    LINK sushisycl_module_dynamic_library
    SOURCES
        compile_backend_source.cpp
        compile_plugin_report.cpp
        test_plugin_folder.cpp)

get_property(plugins GLOBAL PROPERTY SUSHISYCL_TEST_PLUGINS)
add_dependencies(sy_plugin_loader_tests ${plugins})
target_compile_definitions(sy_plugin_loader_tests PRIVATE
    SY_PLUGIN_FOLDERS="${CMAKE_CURRENT_BINARY_DIR}/plugins")
