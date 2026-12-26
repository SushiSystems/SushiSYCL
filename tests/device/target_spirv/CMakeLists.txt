# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_device_checks(sy_target_spirv_checks
    TARGETS spir64
    LINK sushisycl_module_target_spirv
    SOURCES
        compile_current_target.cpp
        compile_spirv_instructions.cpp
        compile_spirv_kernel_object.cpp
        compile_spirv_math.cpp
        compile_spirv_operations.cpp
        compile_spirv_sizes.cpp
        compile_spirv_target.cpp
        compile_spirv_variables.cpp
        compile_spirv_words.cpp)
