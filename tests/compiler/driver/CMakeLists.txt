# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The program the process runner's tests start; it writes its arguments to a file.
add_executable(sy_argument_writer
    argument_writer.cpp argument_writer_linux.cpp argument_writer_windows.cpp)
target_link_libraries(sy_argument_writer PRIVATE sushisycl_module_driver)
sushisycl_apply_build_policy(sy_argument_writer)

sushisycl_add_module_tests(
    MODULE driver
    SOURCES
        compile_compile_outcome.cpp
        compile_device_compiler.cpp
        compile_device_target.cpp
        compile_file_store.cpp
        compile_machine_devices.cpp
        compile_process_runner.cpp
        test_compile_driver.cpp
        test_dependency_file.cpp
        test_device_pipeline/test_arithmetic.cpp
        test_device_pipeline/test_passes.cpp
        test_device_tool.cpp
        test_driver_settings.cpp
        test_front_end.cpp
        test_front_end_jobs.cpp
        test_host_job.cpp
        test_integration_header.cpp
        test_launch_line.cpp
        test_object_host_pass.cpp
        test_object_section.cpp
        test_response_file.cpp
        test_sycl_options.cpp
        test_system_file_store.cpp
        test_system_process_runner/test_arguments.cpp
        test_system_process_runner/test_running_program.cpp
        test_system_process_runner/test_signals_linux.cpp
        test_target_table.cpp
        test_temporary_files.cpp)

add_dependencies(sy_driver_tests sy_argument_writer)
target_compile_definitions(sy_driver_tests PRIVATE
    SY_ARGUMENT_WRITER="$<TARGET_FILE:sy_argument_writer>"
    SY_KERNEL_FRONT_END="${SUSHISYCL_KERNEL_FRONT_END}")
