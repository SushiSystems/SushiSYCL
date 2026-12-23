# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE memory_spaces
    LINK
        sushisycl_module_target_host
        sushisycl_module_work_group_runner
    SOURCES
        compile_decorated.cpp
        compile_element_slice.cpp
        compile_local_memory_plan.cpp
        compile_multi_ptr.cpp
        compile_multi_ptr_declaration.cpp
        test_group_local_memory.cpp
        test_local_accessor.cpp)
