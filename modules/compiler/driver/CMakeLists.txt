# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME driver TIER compiler INTERNAL
    SOURCES
        compile_driver.cpp
        front_end.cpp
        launch_line.cpp
        response_file.cpp
        sycl_options.cpp
        system_process_runner_linux.cpp
        system_process_runner_windows.cpp
        text_file.cpp)
