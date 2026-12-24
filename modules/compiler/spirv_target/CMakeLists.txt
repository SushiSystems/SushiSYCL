# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME spirv_target TIER compiler INTERNAL
    SOURCES
        spirv_compiler.cpp
        spirv_group_sizes.cpp
        spirv_instructions.cpp
        spirv_kernels.cpp
        spirv_target.cpp
    DEPENDS driver)
