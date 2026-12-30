# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE nvptx_target
    LINK
        sushisycl_module_target_contract
    SOURCES
        test_nvptx_compiler/test_generated_code.cpp
        test_nvptx_compiler/test_loop_ends.cpp
        test_nvptx_compiler/test_tool_lines.cpp
        test_nvptx_target.cpp)

target_compile_definitions(sy_nvptx_target_tests PRIVATE
    SY_KERNEL_FRONT_END="${SUSHISYCL_KERNEL_FRONT_END}")
