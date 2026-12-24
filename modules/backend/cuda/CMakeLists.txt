# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME cuda TIER backend INTERNAL
    SOURCES
        cuda_backend.cpp
        cuda_driver.cpp
        cuda_errors.cpp
        cuda_library.cpp
        cuda_library_name_linux.cpp
        cuda_library_name_windows.cpp
        cuda_traits.cpp
        usable_cuda_code.cpp
    DEPENDS backend_interface device_image gpu_driver
    PRIVATE_DEPENDS dynamic_library intel_device_info logging target_contract version)

sushisycl_add_plugin(MODULE cuda ENTRY plugin_entry.cpp)
