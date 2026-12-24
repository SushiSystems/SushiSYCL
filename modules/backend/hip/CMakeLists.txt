# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME hip TIER backend INTERNAL
    SOURCES
        hip_backend.cpp
        hip_driver.cpp
        hip_errors.cpp
        hip_external_memory.cpp
        hip_external_semaphores.cpp
        hip_graphs.cpp
        hip_library.cpp
        hip_library_names_linux.cpp
        hip_library_names_windows.cpp
        hip_open_device.cpp
        hip_peers.cpp
        hip_semaphore_kinds_linux.cpp
        hip_semaphore_kinds_windows.cpp
        hip_traits.cpp
        usable_hip_code.cpp
    DEPENDS backend_interface device_image gpu_driver
    PRIVATE_DEPENDS
        dynamic_library external_resources intel_device_info logging status target_amdgcn version)

sushisycl_add_plugin(MODULE hip ENTRY plugin_entry.cpp)
