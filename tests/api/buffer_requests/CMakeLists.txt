# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE buffer_requests
    SOURCES
        compile_buffer_access.cpp
        compile_buffer_request.cpp
        compile_final_data_callbacks.cpp
        compile_host_memory_callbacks.cpp
        compile_host_mutex_callbacks.cpp)
