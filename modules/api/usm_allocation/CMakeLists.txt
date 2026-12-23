# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME usm_allocation TIER api
    SOURCES
        usm_access.cpp
    DEPENDS devices exceptions properties queues status version
    PRIVATE_DEPENDS backend_interface library_boundary runtime_root usm)
