# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE hip
    LINK
        sushisycl_module_device_architecture
        sushisycl_module_device_info
        sushisycl_module_intel_device_info
        sushisycl_module_logging
        sushisycl_module_runtime_root
        sushisycl_module_target_amdgcn
    SOURCES
        compile_driver_api.cpp
        test_hip_backend/test_devices.cpp
        test_hip_backend/test_plugin.cpp
        test_hip_backend/test_semaphores_linux.cpp
        test_hip_backend/test_semaphores_windows.cpp
        test_hip_driver/test_calls.cpp
        test_hip_driver/test_graphs.cpp
        test_hip_driver/test_tickets.cpp
        test_hip_library.cpp
        test_usable_hip_code.cpp)

# The test of the plugin loads the built library, as the runtime does.
add_dependencies(sy_hip_tests sushisycl_backend_hip)
target_compile_definitions(sy_hip_tests PRIVATE
    SY_PLUGIN_FOLDER="$<TARGET_FILE_DIR:sushisycl_backend_hip>")

# A machine with ROCm compares the declarations with its header.
find_path(SY_HIP_INCLUDE_DIR hip/hip_runtime_api.h HINTS ENV ROCM_PATH ENV HIP_PATH
          PATHS /opt/rocm PATH_SUFFIXES include)
mark_as_advanced(SY_HIP_INCLUDE_DIR)
if(SY_HIP_INCLUDE_DIR)
    # A folder of the system, so the vendor's header is not held to this project's warnings.
    set_property(SOURCE compile_driver_api.cpp APPEND PROPERTY
        COMPILE_OPTIONS "-isystem${SY_HIP_INCLUDE_DIR}")
endif()
