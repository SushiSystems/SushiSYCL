# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME shared_queue TIER api INTERNAL
    SOURCES
        queue_lane.cpp
        retired_queues.cpp
        shared_queue.cpp
    DEPENDS backend_interface commands event_tickets status submission usm
    PRIVATE_DEPENDS logging)
