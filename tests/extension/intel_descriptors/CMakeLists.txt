# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE intel_descriptors RUNTIME
    LINK sushisycl_module_intel_device_info
    SOURCES
        compile_intel_descriptors.cpp
        compile_unit_descriptors.cpp
        test_identity_descriptors.cpp
        test_memory_descriptors.cpp
        test_optional_answer.cpp)
