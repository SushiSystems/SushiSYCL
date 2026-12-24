# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME kernel_registry TIER runtime INTERNAL
    SOURCES
        kernel_names.cpp
        kernel_registry.cpp
    DEPENDS backend_interface kernel_slots status
    PRIVATE_DEPENDS device_image logging)
