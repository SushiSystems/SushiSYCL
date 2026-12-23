# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE kernel_entry
    SOURCES
        compile_front_end.cpp
        test_launch_argument.cpp
    KERNEL_SOURCES
        test_kernel_entry.cpp
        test_kernel_slot_of.cpp)
