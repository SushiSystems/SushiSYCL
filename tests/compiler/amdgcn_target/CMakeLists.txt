# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE amdgcn_target
    LINK
        sushisycl_module_target_contract
    SOURCES
        test_amdgcn_compiler.cpp
        test_amdgcn_target.cpp)
