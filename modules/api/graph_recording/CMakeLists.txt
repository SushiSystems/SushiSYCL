# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME graph_recording TIER api INTERNAL
    SOURCES
        open_graph.cpp
        queue_recorder.cpp
    DEPENDS event_tickets graph status
    PRIVATE_DEPENDS logging)
