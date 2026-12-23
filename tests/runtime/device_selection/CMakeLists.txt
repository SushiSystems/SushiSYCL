# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE device_selection
    LINK sushisycl_module_logging
    SOURCES
        test_default_device.cpp
        test_device_filter.cpp)
