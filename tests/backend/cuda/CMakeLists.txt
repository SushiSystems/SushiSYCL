# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE cuda
    LINK
        sushisycl_module_device_architecture
        sushisycl_module_device_info
        sushisycl_module_intel_device_info
        sushisycl_module_logging
        sushisycl_module_matrix_products
        sushisycl_module_runtime_root
        sushisycl_module_target_nvptx
    SOURCES
        compile_driver_api.cpp
        test_cuda_backend/test_devices.cpp
        test_cuda_backend/test_plugin.cpp
        test_cuda_driver/test_calls.cpp
        test_cuda_driver/test_graphs.cpp
        test_cuda_library.cpp
        test_usable_cuda_code.cpp)

# The test of the plugin loads the built library, as the runtime does.
add_dependencies(sy_cuda_tests sushisycl_backend_cuda)
target_compile_definitions(sy_cuda_tests PRIVATE
    SY_PLUGIN_FOLDER="$<TARGET_FILE_DIR:sushisycl_backend_cuda>")

# A machine with NVIDIA's toolkit compares the declarations with its header.
find_path(SY_CUDA_INCLUDE_DIR cuda.h HINTS ENV CUDA_PATH PATH_SUFFIXES include)
mark_as_advanced(SY_CUDA_INCLUDE_DIR)
if(SY_CUDA_INCLUDE_DIR)
    # A folder of the system, so the vendor's header is not held to this project's warnings.
    set_property(SOURCE compile_driver_api.cpp APPEND PROPERTY
        COMPILE_OPTIONS "-isystem${SY_CUDA_INCLUDE_DIR}")
endif()
