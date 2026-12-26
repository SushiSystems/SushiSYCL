# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME cuda TIER backend INTERNAL
    SOURCES
        cuda_backend.cpp
        cuda_context.cpp
        cuda_driver.cpp
        cuda_graphs.cpp
        cuda_library.cpp
        cuda_library_name_linux.cpp
        cuda_library_name_windows.cpp
        cuda_modules.cpp
        cuda_streams.cpp
        cuda_traits.cpp
        usable_cuda_code.cpp
    DEPENDS backend_interface cuda_interface device_image dynamic_library gpu_driver status
    PRIVATE_DEPENDS logging target_contract target_nvptx version)

sushisycl_add_plugin(MODULE cuda ENTRY plugin_entry.cpp)
