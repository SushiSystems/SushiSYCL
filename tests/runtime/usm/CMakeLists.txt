# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE usm
    LINK
        sushisycl_module_logging
        sushisycl_module_recording_backend
    SOURCES
        compile_ordered_memory.cpp
        compile_scratch_block.cpp
        test_queue_scratch.cpp
        test_scratch_layout.cpp
        test_usm_heap.cpp)
