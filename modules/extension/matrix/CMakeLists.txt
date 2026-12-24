# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME matrix TIER extension HEADER_ONLY
    DEPENDS
        atomics
        current_target
        devices
        index_space
        memory_spaces
        property_lists
        status
        target_contract
        vector_types)
