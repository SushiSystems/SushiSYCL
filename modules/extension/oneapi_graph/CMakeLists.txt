# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME oneapi_graph TIER extension
    SOURCES graph_access.cpp
    DEPENDS devices event_tickets events exceptions properties queues status version
    PRIVATE_DEPENDS library_boundary shared_graphs shared_queue)
