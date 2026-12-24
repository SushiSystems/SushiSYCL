# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_application_tests(benchmark_launch
    SOURCES
        compile_launch_path.cpp
        test_bare_cuda_path.cpp
        test_core_queue.cpp
        test_kernel_paths.cpp
        test_launch_timing.cpp
        test_run_options.cpp)
sushisycl_run_beside_the_runtime(sy_benchmark_launch_tests)
