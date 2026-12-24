# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE oneapi_graph
    SOURCES
        compile_graph_macro.cpp
        test_command_graph/test_recording.cpp
        test_graph_access.cpp
        test_graph_members.cpp
        test_graph_properties.cpp
        test_graph_share.cpp
        test_node.cpp
    KERNEL_SOURCES test_command_graph/test_nodes.cpp
    GPU_SUITES Medium_CommandGraphNodes)
