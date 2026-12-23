# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME device_selection TIER runtime INTERNAL
    SOURCES
        default_device.cpp
        device_filter.cpp
    DEPENDS device_info
    PRIVATE_DEPENDS logging)
