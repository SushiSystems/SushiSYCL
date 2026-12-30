# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE device_math
    SOURCES
        compile_float_format.cpp
        compile_library_definition.cpp
        test_bit_functions.cpp
        test_blending_functions.cpp
        test_choice_functions.cpp
        test_complex_elementary_functions.cpp
        test_complex_functions.cpp
        test_complex_inverse_functions.cpp
        test_complex_power_functions.cpp
        test_derived_functions.cpp
        test_half.cpp
        test_integer_functions.cpp
        test_output_functions.cpp
        test_scaled_functions.cpp
        test_target_functions.cpp)

sushisycl_add_device_checks(sy_device_math_checks
    TARGETS nvidia_gpu_sm_86 amd_gpu_gfx1036 spir64
    LINK
        sushisycl_module_device_math
        sushisycl_module_target_amdgcn
        sushisycl_module_target_nvptx
        sushisycl_module_target_spirv
    SOURCES
        compile_complex_library.cpp
        compile_library_functions.cpp
        compile_microsoft_complex_library.cpp)
