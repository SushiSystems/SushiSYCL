# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE index_space
    SOURCES
        compile_id.cpp
        compile_index_vector.cpp
        compile_item.cpp
        compile_range.cpp)
