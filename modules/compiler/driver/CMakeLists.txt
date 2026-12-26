# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME driver TIER compiler INTERNAL
    SOURCES
        coff_section.cpp
        compile_driver.cpp
        dependency_file.cpp
        device_pipeline.cpp
        device_tool.cpp
        driver_settings.cpp
        elf_section.cpp
        front_end.cpp
        front_end_jobs.cpp
        host_job.cpp
        integration_header.cpp
        launch_line.cpp
        object_host_pass.cpp
        object_section.cpp
        response_file.cpp
        sycl_options.cpp
        system_file_store.cpp
        system_file_store_linux.cpp
        system_file_store_windows.cpp
        system_process_runner_linux.cpp
        system_process_runner_windows.cpp
        target_table.cpp
        temporary_files.cpp
    DEPENDS device_image)
