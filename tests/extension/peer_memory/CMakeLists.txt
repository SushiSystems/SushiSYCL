# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE peer_memory
    LINK
        sushisycl_module_backend_interface
        sushisycl_module_device_info
        sushisycl_module_peer_access
        sushisycl_module_plugin_loader
        sushisycl_module_recording_backend
        sushisycl_module_runtime_root
    SOURCES
        compile_peer_access.cpp
        test_peer_members.cpp
        test_peer_memory_access.cpp)
