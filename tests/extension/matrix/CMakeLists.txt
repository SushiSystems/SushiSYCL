# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE matrix RUNTIME
    SOURCES
        compile_joint_matrix.cpp
        compile_joint_matrix_load_checked.cpp
        compile_joint_matrix_operations.cpp
        compile_joint_matrix_prefetch.cpp
        compile_layout.cpp
        compile_matrix_type.cpp
        compile_prefetch_hints.cpp
        compile_use.cpp
        test_matrix_combinations.cpp
        test_matrix_fragment.cpp
    KERNEL_SOURCES test_joint_matrix_operations.cpp
    GPU_SUITES Medium_JointMatrixOperations)

sushisycl_add_device_checks(sy_matrix_checks
    TARGETS nvidia_gpu_sm_86 amd_gpu_gfx1036 spir64
    LINK
        sushisycl_module_matrix
        sushisycl_module_target_amdgcn
        sushisycl_module_target_nvptx
        sushisycl_module_target_spirv
    SOURCES
        compile_joint_matrix.cpp
        compile_joint_matrix_operations.cpp
        compile_joint_matrix_prefetch.cpp)

# A target with matrix units has no checked load, and a call does not compile there.
sushisycl_add_device_checks(sy_matrix_load_checks
    TARGETS amd_gpu_gfx1036 spir64
    LINK
        sushisycl_module_matrix
        sushisycl_module_target_amdgcn
        sushisycl_module_target_spirv
    SOURCES compile_joint_matrix_load_checked.cpp)
