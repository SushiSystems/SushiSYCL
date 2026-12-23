# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE launch_shapes
    SOURCES
        compile_index64.cpp
        compile_place_shape.cpp
        compile_range64.cpp
        compile_single_index.cpp)
