# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME queues TIER api
    SOURCES
        failure_end.cpp
        group_launch.cpp
        met_needs.cpp
        queue_access.cpp
        row_copy.cpp
    DEPENDS access_modes accessors buffers commands devices event_tickets events exceptions index_space item_shapes kernel_bundles
        launch
        launch_options memory_commands memory_spaces properties reduction status version
    PRIVATE_DEPENDS backend_interface device_info external_resources graph graph_recording group_progress host_tasks library_boundary logging runtime_root
        shared_graphs shared_queue submission usm)
