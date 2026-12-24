# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME kernel_bundles TIER api
    SOURCES
        kernel_access.cpp
        kernel_registration.cpp
    DEPENDS commands devices exceptions kernel_entry kernel_slots status version
    PRIVATE_DEPENDS backend_interface device_info group_progress kernel_registry library_boundary logging
        runtime_root)
