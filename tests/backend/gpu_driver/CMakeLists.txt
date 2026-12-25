# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE gpu_driver
    LINK
        sushisycl_module_graph
        sushisycl_module_intel_device_info
        sushisycl_module_logging
        sushisycl_module_recording_backend
        sushisycl_module_usm
    SOURCES
        compile_command_calls.cpp
        compile_cooperative_calls.cpp
        compile_driver_handles.cpp
        compile_event_calls.cpp
        compile_external_semaphore_calls.cpp
        compile_gpu_driver.cpp
        compile_graph_calls.cpp
        compile_memory_calls.cpp
        compile_module_calls.cpp
        compile_ordered_memory_calls.cpp
        compile_peer_calls.cpp
        compile_stream_calls.cpp
        test_driver_graph.cpp
        test_gpu_device/test_answers.cpp
        test_gpu_device/test_cooperation.cpp
        test_gpu_device/test_external_memory.cpp
        test_gpu_device/test_external_semaphores.cpp
        test_gpu_device/test_foreign_objects.cpp
        test_gpu_device/test_graphs.cpp
        test_gpu_device/test_kernels.cpp
        test_gpu_device/test_markers.cpp
        test_gpu_device/test_memory.cpp
        test_gpu_device/test_peers.cpp
        test_gpu_device/test_streams.cpp
        test_gpu_traits.cpp
        test_node_graph_calls.cpp
        test_platform_handles/test_handles_linux.cpp
        test_platform_handles/test_handles_windows.cpp)
