# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME reduction TIER api HEADER_ONLY
    DEPENDS buffers combining_tree commands current_target device_copyable exceptions
        group_algorithms index_space item_shapes launch_options launch_shapes properties
        span target_contract work_groups)
