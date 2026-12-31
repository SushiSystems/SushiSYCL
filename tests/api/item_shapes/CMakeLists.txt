# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE item_shapes
    SOURCES
        compile_item_shape.cpp
        compile_nd_item_shape.cpp
        compile_range_of.cpp
        compile_single_task_shape.cpp
        compile_work_size_of.cpp)
