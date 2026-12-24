# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME imported_resources TIER extension
    SOURCES resource_access.cpp
    DEPENDS devices events exceptions queues status version
    PRIVATE_DEPENDS
        backend_interface device_info external_resources library_boundary runtime_root)
