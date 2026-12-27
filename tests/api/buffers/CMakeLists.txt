# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE buffers
    SOURCES
        compile_access_kind.cpp
        compile_buffer_allocator.cpp
        compile_buffer_properties.cpp
        test_access_list.cpp
        test_buffer/test_construction.cpp
        test_buffer/test_final_data.cpp
        test_buffer/test_parts.cpp
        test_buffer_owner.cpp
        test_buffer_part.cpp
        test_buffer_plan.cpp
        test_buffer_share.cpp
        test_data_destination.cpp
        test_host_memory.cpp
        test_host_mutex.cpp
        test_owned_request.cpp
        test_shared_buffer_access.cpp)
