# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE shared_buffer
    LINK
        sushisycl_module_cpu_info
        sushisycl_module_host
        sushisycl_module_logging
        sushisycl_module_recording_backend
        sushisycl_module_target_host
    SOURCES
        compile_byte_range.cpp
        compile_guarded_data.cpp
        compile_memory_id.cpp
        compile_region_access.cpp
        test_access_user.cpp
        test_buffer_copies.cpp
        test_command_accesses.cpp
        test_earlier_users.cpp
        test_final_data.cpp
        test_host_access.cpp
        test_mutex_keeper.cpp
        test_mutex_keepers.cpp
        test_mutex_use.cpp
        test_region_map.cpp
        test_shared_buffer/test_data.cpp
        test_shared_buffer/test_end.cpp
        test_shared_buffer/test_mutex.cpp)
