# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE access_modes
    SOURCES
        compile_access_mode.cpp
        compile_access_tags.cpp
        compile_access_target.cpp
        compile_accessor_declarations.cpp
        compile_no_init.cpp)
