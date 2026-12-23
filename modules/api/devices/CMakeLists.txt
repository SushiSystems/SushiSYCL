# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME devices TIER api
    SOURCES
        device_access.cpp
    DEPENDS atomics exceptions index_space properties status version
    PRIVATE_DEPENDS backend_interface device_info library_boundary runtime_root)
