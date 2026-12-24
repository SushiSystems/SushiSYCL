# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE property_lists
    SOURCES
        compile_properties.cpp
        compile_property_order.cpp
        compile_property_value.cpp
        compile_sorted_values.cpp)
