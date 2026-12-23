# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE group_algorithms
    LINK
        sushisycl_module_target_host
        sushisycl_module_work_group_runner
    SOURCES
        compile_function_objects.cpp
        compile_is_group.cpp
        compile_joint_slice.cpp
        compile_known_identity.cpp
        test_group_barrier.cpp
        test_group_exchange.cpp
        test_group_predicates.cpp
        test_group_reductions.cpp
        test_joint_predicates.cpp
        test_joint_reductions.cpp)
