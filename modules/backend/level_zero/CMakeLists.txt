# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME level_zero TIER backend INTERNAL
    SOURCES
        command_stream.cpp
        driver_extensions.cpp
        event_pool.cpp
        importable_kinds.cpp
        level_zero_backend.cpp
        level_zero_context.cpp
        level_zero_cooperation.cpp
        level_zero_driver.cpp
        level_zero_errors.cpp
        level_zero_events.cpp
        level_zero_external_memory.cpp
        level_zero_external_semaphores.cpp
        level_zero_graphs.cpp
        level_zero_kernel.cpp
        level_zero_library.cpp
        level_zero_library_name_linux.cpp
        level_zero_library_name_windows.cpp
        level_zero_memory.cpp
        level_zero_module.cpp
        level_zero_modules.cpp
        level_zero_streams.cpp
        level_zero_traits.cpp
        list_commands.cpp
        marker_event.cpp
        usable_spirv.cpp
    DEPENDS backend_interface device_image dynamic_library gpu_driver status
    PRIVATE_DEPENDS external_resources graph kernel_slots logging target_contract target_spirv
        version)

sushisycl_add_plugin(MODULE level_zero ENTRY plugin_entry.cpp)
