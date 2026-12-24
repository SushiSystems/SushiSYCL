# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE imported_resources
    LINK
        sushisycl_module_backend_interface
        sushisycl_module_device_info
        sushisycl_module_external_resources
        sushisycl_module_plugin_loader
        sushisycl_module_recording_backend
        sushisycl_module_runtime_root
    SOURCES
        compile_external_mem.cpp
        compile_external_mem_descriptor.cpp
        compile_external_mem_handle_type.cpp
        compile_external_semaphore.cpp
        compile_external_semaphore_descriptor.cpp
        compile_external_semaphore_handle_type.cpp
        compile_resource_handles.cpp
        compile_resource_macros.cpp
        test_external_memory_functions.cpp
        test_external_semaphore_functions.cpp
        test_resource_access.cpp
        test_resource_device.cpp
        test_resource_request.cpp
        test_semaphore_members.cpp)
