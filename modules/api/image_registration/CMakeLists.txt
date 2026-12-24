# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME image_registration TIER api
    SOURCES
        image_registration.cpp
    DEPENDS version
    PRIVATE_DEPENDS kernel_registry library_boundary logging runtime_root status)
