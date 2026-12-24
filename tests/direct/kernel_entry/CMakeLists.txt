# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE kernel_entry
    SOURCES
        compile_front_end.cpp
        compile_kernel_name.cpp
        compile_source_anchor.cpp
        test_group_item.cpp
        test_launch_argument.cpp
        test_range_item.cpp
    KERNEL_SOURCES
        test_kernel_entry.cpp
        test_kernel_slot_of.cpp)

sushisycl_add_device_checks(sy_kernel_entry_checks
    TARGETS nvidia_gpu_sm_86 amd_gpu_gfx1036 spir64
    LINK
        sushisycl_module_kernel_entry
        sushisycl_module_target_amdgcn
        sushisycl_module_target_nvptx
        sushisycl_module_target_spirv
    SOURCES
        compile_device_invoker.cpp)
