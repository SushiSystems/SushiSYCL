# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME gpu_driver TIER backend INTERNAL
    SOURCES
        event_clock.cpp
        external_descriptions.cpp
        gpu_allocations.cpp
        gpu_context.cpp
        gpu_cooperation.cpp
        gpu_device.cpp
        gpu_external_memory.cpp
        gpu_external_semaphores.cpp
        gpu_graphs.cpp
        gpu_kernel_loader.cpp
        gpu_marker.cpp
        gpu_memory.cpp
        gpu_ordered_memory.cpp
        gpu_peers.cpp
        gpu_stream.cpp
        gpu_traits.cpp
        grid_launch.cpp
        lowered_graph.cpp
        node_graph.cpp
        node_graph_calls.cpp
        platform_handles_linux.cpp
        platform_handles_windows.cpp
        split_commands.cpp
    DEPENDS backend_interface device_image device_info external_resources group_progress kernel_slots
        launch_groups peer_access status
    PRIVATE_DEPENDS
        allocation_table
        device_architecture
        graph
        intel_device_info
        logging
        matrix_products
        target_contract
        usm)
