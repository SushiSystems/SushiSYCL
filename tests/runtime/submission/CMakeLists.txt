# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE submission
    LINK
        sushisycl_module_logging
        sushisycl_module_recording_backend
    SOURCES
        compile_command.cpp
        test_failure_cell.cpp
        test_in_order_queue/test_after.cpp
        test_in_order_queue/test_commands.cpp
        test_mark.cpp
        test_stream_commands.cpp)
