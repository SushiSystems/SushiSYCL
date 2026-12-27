# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE queues
    LINK
        sushisycl_module_external_resources
        sushisycl_module_logging
        sushisycl_module_recording_backend
        sushisycl_module_shared_queue
    SOURCES
        compile_byte_rows.cpp
        compile_graph_state.cpp
        compile_host_task_request.cpp
        compile_queue_properties.cpp
        compile_queue_request.cpp
        compile_region_fill.cpp
        test_command_slot.cpp
        test_copy_side.cpp
        test_failure_handler.cpp
        test_held_accesses.cpp
        test_kept_host_task.cpp
        test_queue/test_barriers.cpp
        test_queue/test_identity.cpp
        test_queue/test_memory.cpp
        test_queue/test_threads.cpp
        test_queue_access.cpp
        test_queue_commands.cpp
    KERNEL_SOURCES
        test_handler.cpp
        test_queue/test_buffer_copies.cpp
        test_queue/test_buffer_mutex.cpp
        test_queue/test_buffers.cpp
        test_queue/test_groups.cpp
        test_queue/test_host_tasks.cpp
        test_queue/test_kernels.cpp
        test_queue/test_profiling.cpp
        test_queue/test_reductions.cpp
    GPU_SUITES
        Medium_BufferBehindAMutex
        Medium_QueueBufferCopies
        Medium_QueueBuffers
        Medium_QueueGroups
        Medium_QueueKernels
        Medium_QueueReductions)
