# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME buffers TIER api
    SOURCES
        shared_buffer_access.cpp
    DEPENDS access_modes buffer_requests device_copyable devices event_tickets exceptions
        index_space properties status version
    PRIVATE_DEPENDS library_boundary logging shared_buffer shared_queue)
