# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE launch_options
    LINK
        sushisycl_module_launch
        sushisycl_module_launch_shapes
    SOURCES
        compile_cooperative.cpp
        compile_dynamic_local.cpp
    KERNEL_SOURCES
        test_kernel_scratch.cpp)
