# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME shared_queue TIER api INTERNAL
    SOURCES
        command_times.cpp
        drain_state.cpp
        host_task_marks.cpp
        queue_lane.cpp
        requested_launch.cpp
        retired_objects.cpp
        shared_queue.cpp
    DEPENDS backend_interface commands event_tickets host_tasks status submission usm
    PRIVATE_DEPENDS logging)
