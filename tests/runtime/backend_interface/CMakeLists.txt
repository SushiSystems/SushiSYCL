# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE backend_interface
    SOURCES
        compile_backend.cpp
        compile_group_limits.cpp
        compile_kernel_launch.cpp
        compile_kernel_loader.cpp
        compile_marker.cpp
        compile_memory.cpp
        compile_own_object.cpp
        compile_plugin_entry.cpp
        compile_stream.cpp
        compile_strided_copy.cpp
        test_backend_object.cpp
        test_class_key.cpp
        test_context.cpp
        test_device.cpp
        test_device_flag.cpp
        test_module_cache.cpp)
