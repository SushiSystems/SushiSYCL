# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Libraries with one source: a test that leaves one loaded for good has it to itself.
foreach(name IN ITEMS sy_kept_library sy_loaded_library sy_pinned_library)
    add_library(${name} MODULE loadable_library.cpp)
    set_target_properties(${name} PROPERTIES CXX_VISIBILITY_PRESET hidden)
    target_link_libraries(${name} PRIVATE sushisycl_module_version)
    target_compile_definitions(${name} PRIVATE SUSHISYCL_EXPORTS)
    sushisycl_apply_build_policy(${name})
endforeach()

sushisycl_add_module_tests(
    MODULE dynamic_library
    SOURCES
        test_dynamic_library.cpp
        test_function_finder.cpp
        test_library_location.cpp
        test_loaded_functions.cpp
        test_named_function.cpp)

add_dependencies(sy_dynamic_library_tests
    sy_kept_library sy_loaded_library sy_pinned_library)
target_compile_definitions(sy_dynamic_library_tests PRIVATE
    SY_KEPT_LIBRARY="$<TARGET_FILE:sy_kept_library>"
    SY_LOADED_LIBRARY="$<TARGET_FILE:sy_loaded_library>"
    SY_PINNED_LIBRARY="$<TARGET_FILE:sy_pinned_library>")
