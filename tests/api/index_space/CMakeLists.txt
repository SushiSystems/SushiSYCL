# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE index_space
    LINK
        sushisycl_module_target_host
        sushisycl_module_work_group_runner
    SOURCES
        compile_contiguous_block.cpp
        compile_device_event.cpp
        compile_group.cpp
        compile_id.cpp
        compile_index_vector.cpp
        compile_item.cpp
        compile_linear_index.cpp
        compile_nd_item.cpp
        compile_nd_range.cpp
        compile_range.cpp
        compile_uniform_range.cpp
        test_group_copy.cpp
        test_sub_group.cpp)
