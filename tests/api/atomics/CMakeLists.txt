# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE atomics
    SOURCES
        compile_address_space.cpp
        compile_atomic_fence.cpp
        compile_atomic_ref.cpp
        compile_memory_order.cpp
        compile_memory_order_traits.cpp
        compile_memory_scope.cpp
        test_atomic_integer.cpp
        test_atomic_number.cpp
        test_atomic_object.cpp
        test_atomic_pointer.cpp)
