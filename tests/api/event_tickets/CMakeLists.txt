# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE event_tickets
    SOURCES
        compile_command_period.cpp
        compile_event_reference.cpp
        compile_queue_callbacks.cpp
        compile_recorded_ticket.cpp
        test_share.cpp)
