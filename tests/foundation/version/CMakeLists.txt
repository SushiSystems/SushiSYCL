# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# CMakeLists.txt

sushisycl_add_module_tests(
    MODULE version
    SOURCES
        compile_export.cpp
        test_version.cpp)
