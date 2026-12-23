# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE launch
    LINK
        sushisycl_module_launch_options
        sushisycl_module_launch_shapes
    KERNEL_SOURCES test_launch.cpp)
