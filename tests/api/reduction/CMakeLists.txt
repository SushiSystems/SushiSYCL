# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE reduction RUNTIME
    LINK
        sushisycl_module_launch
        sushisycl_module_target_host
        sushisycl_module_work_group_runner
    SOURCES
        compile_array_reducer.cpp
        compile_identity_source.cpp
        compile_range_slice.cpp
        compile_reducer.cpp
        compile_reduction_arguments.cpp
        compile_reduction_properties.cpp
        test_array_partial.cpp
        test_array_reduction_term.cpp
        test_buffer_reduction.cpp
        test_group_partial.cpp
        test_group_total.cpp
        test_partial_value.cpp
        test_reduction.cpp
        test_reduction_kernels.cpp
        test_reduction_term.cpp
        test_span_reduction.cpp
        test_starts_from_identity.cpp
        test_term_pack.cpp
    KERNEL_SOURCES
        test_launch_reductions.cpp)
