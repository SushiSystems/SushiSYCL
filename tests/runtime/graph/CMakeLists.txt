# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE graph
    LINK sushisycl_module_recording_backend
    SOURCES
        compile_graph_capability.cpp
        compile_graph_node.cpp
        compile_update_outcome.cpp
        test_executable_graph.cpp
        test_graph.cpp
        test_graph_launch_command.cpp
        test_graph_scratch.cpp
        test_graph_stream.cpp
        test_replayed_graph.cpp)
