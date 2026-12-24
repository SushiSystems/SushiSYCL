# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE cuda_interface
    LINK sushisycl_module_logging
    SOURCES
        compile_driver_functions.cpp
        compile_driver_status.cpp
        compile_vendor.cpp
        test_device_listing.cpp
        test_device_traits.cpp
        test_driver_address.cpp
        test_driver_cooperation.cpp
        test_driver_errors.cpp
        test_driver_events.cpp
        test_driver_external_memory.cpp
        test_driver_external_semaphores.cpp
        test_driver_graphs.cpp
        test_driver_memory.cpp
        test_driver_modules.cpp
        test_driver_ordered_memory.cpp
        test_driver_peers.cpp
        test_driver_streams.cpp
        test_external_descriptions.cpp
        test_graph_nodes.cpp
        test_launch_argument.cpp
        test_open_device.cpp
        test_shared_parts.cpp)
