# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE architectures RUNTIME
    SOURCES
        compile_arch_category.cpp
        compile_architecture.cpp
        compile_architecture_conditions.cpp
        compile_listed_architecture.cpp
        compile_vendor_versions.cpp
        test_architecture_descriptor.cpp
        test_if_architecture/test_conditions.cpp
    KERNEL_SOURCES test_if_architecture/test_kernels.cpp
    GPU_SUITES Medium_IfArchitectureInKernels)

sushisycl_add_device_checks(sy_architectures_checks
    TARGETS nvidia_gpu_sm_86 amd_gpu_gfx1036 spir64
    LINK
        sushisycl_module_architectures
        sushisycl_module_target_amdgcn
        sushisycl_module_target_nvptx
        sushisycl_module_target_spirv
    SOURCES compile_architecture_conditions.cpp)
