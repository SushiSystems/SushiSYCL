# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE shared_queue
    LINK
        sushisycl_module_graph_recording
        sushisycl_module_logging
        sushisycl_module_recording_backend
    SOURCES
        compile_drainable.cpp
        compile_empty_command.cpp
        compile_mark_list.cpp
        test_command_times.cpp
        test_drain_state.cpp
        test_given_command.cpp
        test_host_task_marks.cpp
        test_kept_queue.cpp
        test_queue_lane.cpp
        test_requested_launch.cpp
        test_retired_objects.cpp
        test_shared_queue/test_barriers.cpp
        test_shared_queue/test_beside.cpp
        test_shared_queue/test_dependencies.cpp
        test_shared_queue/test_end.cpp
        test_shared_queue/test_failures.cpp
        test_shared_queue/test_host_tasks.cpp
        test_shared_queue/test_recording.cpp
        test_shared_queue/test_scratch.cpp)
