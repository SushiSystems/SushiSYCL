# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME submission TIER runtime INTERNAL
    SOURCES
        in_order_queue.cpp
        mark.cpp
        mark_pool.cpp
    DEPENDS backend_interface status
    PRIVATE_DEPENDS logging)
