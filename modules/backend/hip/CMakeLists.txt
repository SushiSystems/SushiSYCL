# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME hip TIER backend INTERNAL
    SOURCES
        completion_tickets.cpp
        hip_backend.cpp
        hip_context.cpp
        hip_driver.cpp
        hip_graphs.cpp
        hip_library.cpp
        hip_library_names_linux.cpp
        hip_library_names_windows.cpp
        hip_modules.cpp
        hip_semaphore_kinds_linux.cpp
        hip_semaphore_kinds_windows.cpp
        hip_streams.cpp
        hip_traits.cpp
        hip_wait_check_linux.cpp
        hip_wait_check_windows.cpp
        ticketed_events.cpp
        ticketed_streams.cpp
        usable_hip_code.cpp
    DEPENDS backend_interface cuda_interface device_image dynamic_library gpu_driver status
    PRIVATE_DEPENDS external_resources logging target_amdgcn version)

sushisycl_add_plugin(MODULE hip ENTRY plugin_entry.cpp)
