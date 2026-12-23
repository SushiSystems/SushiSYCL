# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE work_groups
    LINK
        sushisycl_module_target_host
        sushisycl_module_work_group_runner
    SOURCES
        test_barrier.cpp
        test_group_algorithms.cpp
        test_group_kinds.cpp
        test_local_memory.cpp)
