# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME backend_interface TIER runtime INTERNAL HEADER_ONLY
    DEPENDS device_image device_info kernel_slots status)
