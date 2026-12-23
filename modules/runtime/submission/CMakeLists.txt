# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME submission TIER runtime INTERNAL
    SOURCES
        held_commands.cpp
        held_launch.cpp
        host_mark_record.cpp
        host_point.cpp
        in_order_queue.cpp
        issue_gate.cpp
        issue_waiters.cpp
        mark.cpp
        mark_pool.cpp
        self_wait.cpp
        stream_mark_record.cpp
    DEPENDS backend_interface status
    PRIVATE_DEPENDS logging)
