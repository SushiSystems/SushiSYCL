# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE group_progress
    LINK sushisycl_module_recording_backend
    SOURCES
        compile_cooperative_launch.cpp
        compile_progress_guarantee.cpp
        compile_progress_queries.cpp
        test_cooperative_launch_commands.cpp)
