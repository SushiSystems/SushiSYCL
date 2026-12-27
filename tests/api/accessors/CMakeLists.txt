# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE accessors RUNTIME
    SOURCES
        test_accessed_elements.cpp
        test_accessor.cpp
        test_accessor_arguments.cpp
        test_accessor_parts.cpp
        test_accessor_properties.cpp
        test_element_iterator.cpp
        test_host_accessor.cpp)
