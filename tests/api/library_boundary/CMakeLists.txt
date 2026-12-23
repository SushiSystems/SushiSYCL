# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE library_boundary
    LINK sushisycl_module_logging
    SOURCES
        compile_library_boundary_log_category.cpp
        test_at_boundary.cpp)
