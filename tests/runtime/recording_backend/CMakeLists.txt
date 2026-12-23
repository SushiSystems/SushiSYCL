# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE recording_backend
    SOURCES
        compile_recording.cpp
        test_recording_context.cpp
        test_recording_marker.cpp
        test_recording_memory.cpp
        test_recording_module_cache.cpp
        test_recording_stream.cpp)
