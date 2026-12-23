# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE math
    SOURCES
        compile_apply_to_operands.cpp
        compile_operand_values.cpp
        test_common_functions.cpp
        test_fast_functions.cpp
        test_geometric_functions.cpp
        test_integer_functions.cpp
        test_math_functions.cpp
        test_relational_functions.cpp
        test_vector_length.cpp)
