# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE target_contract
    SOURCES
        compile_architecture_number.cpp
        compile_atomic_access.cpp
        compile_group_scope.cpp
        compile_gpu_range_group.cpp
        compile_has_half_products.cpp
        compile_has_launch_place.cpp
        compile_has_math.cpp
        compile_is_target_intrinsics.cpp
        compile_local_alignment.cpp
        compile_matrix_order.cpp
        compile_memory_order.cpp
        compile_memory_space.cpp
        compile_takes_fixed_sizes.cpp
        compile_work_item_place.cpp)
