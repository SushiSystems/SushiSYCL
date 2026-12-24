# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE kernel_bundles
    LINK
        sushisycl_module_kernel_registry
        sushisycl_module_launch_shapes
        sushisycl_module_runtime_root
        sushisycl_module_target_host
    SOURCES
        compile_bundle_state.cpp
        compile_kernel_queries.cpp
        test_bundle_record.cpp
        test_kernel_access.cpp
        test_kernel_registration.cpp
    KERNEL_SOURCES
        test_find_kernel_bundle.cpp
        test_kernel.cpp
        test_kernel_bundle.cpp
        test_kernel_id.cpp
        test_register_kernel.cpp)
