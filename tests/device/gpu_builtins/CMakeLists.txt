# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_device_checks(sy_gpu_builtins_checks
    TARGETS nvidia_gpu_sm_86 amd_gpu_gfx1036
    LINK sushisycl_module_gpu_builtins
    SOURCES
        compile_front_end_memory.cpp
        compile_memory_comparison.cpp
        compile_native_half.cpp
        compile_scoped_operations.cpp
        compile_spaced_atomics.cpp
        compile_trap_refusal.cpp
        compile_unused_sizes.cpp)
