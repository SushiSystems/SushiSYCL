# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE image_registration
    LINK
        sushisycl_module_device_image
        sushisycl_module_kernel_registry
        sushisycl_module_logging
        sushisycl_module_recording_backend
        sushisycl_module_runtime_root
    SOURCES
        test_image_registration.cpp)
