# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE exceptions
    SOURCES
        test_errc.cpp
        test_exception.cpp
        test_exception_list.cpp
        test_failure.cpp)
