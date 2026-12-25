# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_application_tests(benchmark_compile_time
    SOURCES
        test_command_words.cpp
        test_compile_case.cpp
        test_compile_database.cpp
        test_compile_timing.cpp
        test_processor_clock.cpp
        test_run_options.cpp)
