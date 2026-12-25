# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE host
    LINK
        sushisycl_module_device_architecture
        sushisycl_module_device_info
        sushisycl_module_group_progress
        sushisycl_module_logging
        sushisycl_module_recording_backend
        sushisycl_module_runtime_root
        sushisycl_module_submission
        sushisycl_module_target_host
        sushisycl_module_usm
    SOURCES
        test_host_backend/test_copies.cpp
        test_host_backend/test_device.cpp
        test_host_backend/test_foreign_objects.cpp
        test_host_backend/test_groups.cpp
        test_host_backend/test_kernels.cpp
        test_host_backend/test_markers.cpp
        test_host_backend/test_memory.cpp
        test_host_backend/test_order.cpp
        test_host_backend/test_plugin.cpp
        test_host_backend/test_queue.cpp)

# The test of the plugin loads the built library, as the runtime does.
add_dependencies(sy_host_tests sushisycl_backend_host)
target_compile_definitions(sy_host_tests PRIVATE
    SY_PLUGIN_FOLDER="$<TARGET_FILE_DIR:sushisycl_backend_host>")
