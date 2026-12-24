# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE span
    LINK sushisycl_module_device_copyable
    SOURCES
        compile_span_size.cpp
        compile_span_sources.cpp
        test_span.cpp)
