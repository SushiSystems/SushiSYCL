# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE kernel_properties
    LINK sushisycl_module_host sushisycl_module_queues
    SOURCES
        compile_device_has.cpp
        compile_sub_group_size.cpp
        compile_work_group_size.cpp
        compile_work_item_counts.cpp
    KERNEL_SOURCES test_embedded_properties.cpp)
