# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE vector_types
    SOURCES
        compile_bit_cast.cpp
        compile_byte.cpp
        compile_each_element.cpp
        compile_elem.cpp
        compile_element_load.cpp
        compile_element_names.cpp
        compile_element_operators.cpp
        compile_element_traits.cpp
        compile_group_parts.cpp
        compile_half.cpp
        compile_half_limits.cpp
        compile_marray.cpp
        compile_marray_aliases.cpp
        compile_rounding_mode.cpp
        compile_simple_swizzles.cpp
        compile_single_element.cpp
        compile_swizzle.cpp
        compile_vec_aliases.cpp
        compile_vector_features.cpp
        compile_vector_members.cpp
        compile_vector_views.cpp
        test_convert_number.cpp
        test_vec.cpp
    UNITY_SKIP compile_simple_swizzles.cpp)
