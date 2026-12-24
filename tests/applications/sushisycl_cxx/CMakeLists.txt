# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_application_tests(sushisycl_cxx
    SOURCES test_compile_program.cpp)

sushisycl_add_device_checks(sy_application_sushisycl_cxx_checks
    TARGETS nvidia_gpu_sm_86 amd_gpu_gfx1036 spir64
    LINK
        sushisycl_module_spec_headers
        sushisycl_module_target_amdgcn
        sushisycl_module_target_nvptx
        sushisycl_module_target_spirv
    SOURCES device_headers/compile_wchar.cpp)
