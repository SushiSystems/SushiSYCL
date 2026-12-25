# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE spec_headers RUNTIME
    SOURCES
        compile_sycl.cpp
        ext/oneapi/compile_bindless_images.cpp
        ext/oneapi/compile_free_function_queries.cpp
        ext/oneapi/compile_group_local_memory.cpp
        ext/oneapi/experimental/compile_enqueue_functions.cpp
        ext/oneapi/experimental/compile_graph.cpp
        ext/oneapi/matrix/compile_matrix.cpp
    KERNEL_SOURCES
        test_sycl/test_math.cpp
        test_sycl/test_programs.cpp
    GPU_SUITES Medium_Sycl Medium_SyclMath)
