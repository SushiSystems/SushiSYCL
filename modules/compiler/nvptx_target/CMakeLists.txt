# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME nvptx_target TIER compiler INTERNAL
    SOURCES
        nvptx_architecture.cpp
        nvptx_compiler.cpp
        nvptx_target.cpp
        ptx_entries.cpp
        ptx_group_sizes.cpp
        ptx_loop_ends.cpp
    DEPENDS driver
    PRIVATE_DEPENDS target_contract target_nvptx)
