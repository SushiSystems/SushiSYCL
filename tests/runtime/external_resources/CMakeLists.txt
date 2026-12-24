# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE external_resources
    LINK sushisycl_module_recording_backend
    SOURCES
        compile_external_memory.cpp
        compile_external_memory_kind.cpp
        compile_external_resource.cpp
        compile_external_resource_queries.cpp
        compile_external_semaphore.cpp
        compile_external_semaphore_kind.cpp
        test_semaphore_commands.cpp)
