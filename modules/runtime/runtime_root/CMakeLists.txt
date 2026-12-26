# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME runtime_root TIER runtime INTERNAL
    SOURCES
        environment_linux.cpp
        environment_windows.cpp
        logged_plugin_report.cpp
        process_runtime.cpp
        runtime.cpp
        runtime_device.cpp
    DEPENDS backend_interface device_info host_tasks kernel_registry plugin_loader status submission
        usm
    PRIVATE_DEPENDS device_selection dynamic_library logging)
