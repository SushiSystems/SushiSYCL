# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE host_tasks
    LINK
        sushisycl_module_logging
        sushisycl_module_recording_backend
    SOURCES
        test_host_tasks.cpp
        test_host_threads.cpp)
