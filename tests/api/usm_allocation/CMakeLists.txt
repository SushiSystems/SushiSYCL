# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE usm_allocation
    SOURCES
        compile_alloc.cpp
        test_allocation_request.cpp
        test_device_allocation.cpp
        test_host_allocation.cpp
        test_kind_allocation.cpp
        test_shared_allocation.cpp
        test_usm_access.cpp
        test_usm_allocator.cpp
        test_usm_pointers.cpp)
