# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE forward_progress RUNTIME
    LINK sushisycl_module_group_progress
    SOURCES
        compile_execution_scope.cpp
        compile_forward_progress.cpp
        compile_forward_progress_guarantee.cpp
        test_progress_descriptors.cpp
    KERNEL_SOURCES
        compile_progress_rules.cpp
        test_kernel_queue_queries.cpp
        test_progress_properties.cpp
        test_use_root_sync.cpp
    GPU_SUITES Medium_UseRootSync)
