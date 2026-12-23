# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME host_tasks TIER runtime INTERNAL
    SOURCES
        host_task.cpp
        host_tasks.cpp
        host_threads.cpp
    DEPENDS status submission
    PRIVATE_DEPENDS logging)

find_package(Threads REQUIRED)
target_link_libraries(sushisycl_module_host_tasks PUBLIC Threads::Threads)
