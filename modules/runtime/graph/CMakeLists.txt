# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME graph TIER runtime INTERNAL
    SOURCES
        executable_graph.cpp
        graph.cpp
        graph_scratch.cpp
        graph_stream.cpp
        replayed_graph.cpp
    DEPENDS backend_interface status submission usm)
