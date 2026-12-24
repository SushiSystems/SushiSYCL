# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE shared_graphs
    LINK
        sushisycl_module_recording_backend
        sushisycl_module_submission
        sushisycl_module_usm
    SOURCES
        test_launched_graph.cpp
        test_shared_executable.cpp
        test_shared_graph.cpp)
