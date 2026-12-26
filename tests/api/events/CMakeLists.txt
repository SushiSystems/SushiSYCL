# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE events
    SOURCES
        compile_profiling_queries.cpp
        test_command_times_access.cpp
        test_dependency_list.cpp
        test_ended_event_number.cpp
        test_event.cpp
        test_queue_share.cpp
        test_shared_queue_access.cpp
        test_times_share.cpp)
