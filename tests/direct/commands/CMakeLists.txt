# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE commands
    LINK sushisycl_module_target_host
    SOURCES
        compile_call_kernel.cpp
        compile_declared_value.cpp
        compile_device_needs.cpp
        compile_group_needs.cpp
        compile_is_commands.cpp
        compile_is_launch_option.cpp
        compile_is_launch_shape.cpp
        compile_item_indices.cpp
        compile_kernel_needs.cpp
        compile_launch_request.cpp
        compile_may_copy_bytes.cpp
        compile_range_division.cpp
        compile_scratch_request.cpp
        compile_user_kernel.cpp
        compile_work_size.cpp
        test_narrow_divisor.cpp
        test_numbered_range.cpp)
