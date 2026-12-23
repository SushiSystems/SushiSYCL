# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME fiber TIER foundation INTERNAL
    SOURCES
        fiber_set_linux.cpp
        fiber_set_windows.cpp
        stack_switch_linux.cpp)
