# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME events TIER api
    SOURCES
        command_times_access.cpp
        ended_event_number.cpp
        shared_queue_access.cpp
    DEPENDS devices event_tickets exceptions status version
    PRIVATE_DEPENDS library_boundary shared_queue)
