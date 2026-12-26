# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_device_checks(sy_target_nvptx_checks
    TARGETS nvidia_gpu_sm_86 nvidia_gpu_sm_86-generic
    LINK sushisycl_module_target_nvptx
    SOURCES
        compile_current_target.cpp
        compile_nvptx_generic_name.cpp
        compile_nvptx_kernel_object.cpp
        compile_nvptx_math.cpp
        compile_nvptx_matrix.cpp
        compile_nvptx_sizes.cpp
        compile_nvptx_target.cpp)
