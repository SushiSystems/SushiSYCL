# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME usm TIER runtime INTERNAL
    SOURCES
        queue_scratch.cpp
        usm_heap.cpp
    DEPENDS backend_interface status submission
    PRIVATE_DEPENDS logging)
