# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME peer_memory TIER extension
    SOURCES peer_memory_access.cpp
    DEPENDS devices exceptions status version
    PRIVATE_DEPENDS backend_interface library_boundary peer_access runtime_root)
