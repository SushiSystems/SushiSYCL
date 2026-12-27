# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME spec_headers TIER umbrella HEADER_ONLY
    DEPENDS
        access_modes
        accessors
        architectures
        atomics
        buffers
        device_copyable
        device_math
        devices
        enqueue_functions
        events
        exceptions
        feature_macros
        forward_progress
        group_algorithms
        imported_resources
        index_space
        intel_descriptors
        kernel_bundles
        kernel_properties
        math
        matrix
        memory_spaces
        oneapi_graph
        peer_memory
        properties
        property_lists
        queues
        reduction
        span
        usm_allocation
        vector_types)
