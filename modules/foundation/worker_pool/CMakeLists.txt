# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME worker_pool TIER foundation INTERNAL
    SOURCES
        worker_pool.cpp)
find_package(Threads REQUIRED)
target_link_libraries(sushisycl_module_worker_pool PUBLIC Threads::Threads)
