# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE enqueue_functions
    LINK sushisycl_module_host sushisycl_module_reduction
    SOURCES
        compile_launch_config.cpp
        test_barrier_functions.cpp
        test_memory_functions.cpp
        test_submit.cpp
    KERNEL_SOURCES test_kernel_functions.cpp)
