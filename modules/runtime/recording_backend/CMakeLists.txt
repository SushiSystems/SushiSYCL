# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME recording_backend TIER runtime INTERNAL
    SOURCES
        recording_context.cpp
        recording_marker.cpp
        recording_memory.cpp
        recording_module_cache.cpp
        recording_stream.cpp
    DEPENDS backend_interface kernel_slots status)
