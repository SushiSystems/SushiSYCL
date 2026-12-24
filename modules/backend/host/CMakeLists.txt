# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME host TIER backend INTERNAL
    SOURCES
        command_lane.cpp
        host_backend.cpp
        host_commands.cpp
        host_context.cpp
        host_cooperation.cpp
        host_device.cpp
        host_kernel_loader.cpp
        host_marker.cpp
        host_memory.cpp
        host_stream.cpp
        host_workers.cpp
        resident_groups.cpp
        stream_progress.cpp
    DEPENDS backend_interface cpu_info
    PRIVATE_DEPENDS
        allocation_table
        device_architecture
        device_info
        group_progress
        logging
        status
        target_contract
        target_host
        version
        work_group_runner
        worker_pool)

sushisycl_add_plugin(MODULE host ENTRY plugin_entry.cpp)
