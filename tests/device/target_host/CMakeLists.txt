# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE target_host
    SOURCES
        compile_current_target.cpp
        compile_group_context.cpp
        compile_host_architecture.cpp
        compile_host_kernel.cpp
        compile_native_order.cpp
        test_group_items.cpp
        test_host_atomics.cpp
        test_host_half.cpp
        test_host_math.cpp
        test_host_target.cpp
        test_range_chunk.cpp)
