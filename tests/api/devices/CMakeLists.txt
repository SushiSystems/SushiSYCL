# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE devices
    LINK
        sushisycl_module_device_info
        sushisycl_module_host
    SOURCES
        compile_aspect.cpp
        compile_backend.cpp
        compile_device_type.cpp
        test_context.cpp
        test_context_access.cpp
        test_device.cpp
        test_device_access.cpp
        test_device_queries.cpp
        test_device_question.cpp
        test_device_selector.cpp
        test_float_queries.cpp
        test_image_queries.cpp
        test_memory_queries.cpp
        test_partition_queries.cpp
        test_platform.cpp
        test_text_reading.cpp
        test_vector_queries.cpp)
