# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE work_group_runner
    LINK sushisycl_module_target_host
    SOURCES
        test_local_memory.cpp
        test_work_group_runner/test_barriers.cpp
        test_work_group_runner/test_exchanges.cpp
        test_work_group_runner/test_memory.cpp
        test_work_group_runner/test_refusals.cpp
    BENCHMARKS
        benchmark_work_group_runner.cpp)
