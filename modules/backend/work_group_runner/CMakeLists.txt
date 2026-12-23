# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME work_group_runner TIER backend INTERNAL
    SOURCES
        local_memory.cpp
        work_group_runner.cpp
    DEPENDS fiber target_contract target_host
    PRIVATE_DEPENDS logging)
