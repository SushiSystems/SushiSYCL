# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_device_checks(sy_target_amdgcn_checks
    TARGETS amd_gpu_gfx1036 amd_gpu_gfx10-3-generic
    LINK sushisycl_module_target_amdgcn
    SOURCES
        compile_amdgcn_architecture.cpp
        compile_amdgcn_generic_architectures.cpp
        compile_amdgcn_kernel_object.cpp
        compile_amdgcn_math.cpp
        compile_amdgcn_target.cpp
        compile_current_target.cpp)
