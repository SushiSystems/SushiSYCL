# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME amdgcn_target TIER compiler INTERNAL
    SOURCES
        amdgcn_architecture.cpp
        amdgcn_compiler.cpp
        amdgcn_target.cpp
        code_object_kernels.cpp
    DEPENDS driver
    PRIVATE_DEPENDS target_amdgcn target_contract)
