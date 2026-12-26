# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE device_info
    SOURCES
        compile_core_aspects.cpp
        compile_core_queries.cpp
        compile_device_kind.cpp
        compile_vector_queries.cpp
        test_device_facts.cpp
        test_device_query.cpp
        test_float_features.cpp)
