# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME cuda_interface TIER backend INTERNAL
    SOURCES
        device_listing.cpp
        driver_errors.cpp
        external_descriptions.cpp
    DEPENDS backend_interface dynamic_library external_resources gpu_driver intel_device_info
        status
    PRIVATE_DEPENDS logging)
