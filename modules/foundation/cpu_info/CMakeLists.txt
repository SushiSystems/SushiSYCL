# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME cpu_info TIER foundation INTERNAL
    SOURCES
        cpu_info.cpp
        system_cpu_linux.cpp
        system_cpu_windows.cpp)
if(WIN32)
    target_link_libraries(sushisycl_module_cpu_info PRIVATE advapi32)
endif()
