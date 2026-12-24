# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME shared_graphs TIER api INTERNAL
    SOURCES
        launched_graph.cpp
        shared_executable.cpp
        shared_graph.cpp
    DEPENDS event_tickets events graph graph_recording shared_queue status
    PRIVATE_DEPENDS logging)
