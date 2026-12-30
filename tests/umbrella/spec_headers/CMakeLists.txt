# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE spec_headers RUNTIME
    LINK sushisycl_module_dynamic_library
    SOURCES
        compile_sycl.cpp
        ext/oneapi/compile_bindless_images.cpp
        ext/oneapi/compile_free_function_queries.cpp
        ext/oneapi/compile_group_local_memory.cpp
        ext/oneapi/experimental/compile_enqueue_functions.cpp
        ext/oneapi/experimental/compile_graph.cpp
        ext/oneapi/matrix/compile_matrix.cpp
        ext/oneapi/test_bindless_images/shared_imports_linux.cpp
        ext/oneapi/test_bindless_images/shared_imports_windows.cpp
        ext/oneapi/test_bindless_images/test_memory.cpp
        ext/oneapi/test_bindless_images/test_semaphores.cpp
        ext/oneapi/test_bindless_images/vulkan_buffer.cpp
        ext/oneapi/test_bindless_images/vulkan_commands.cpp
        ext/oneapi/test_bindless_images/vulkan_device.cpp
        ext/oneapi/test_bindless_images/vulkan_instance.cpp
        ext/oneapi/test_bindless_images/vulkan_platform_linux.cpp
        ext/oneapi/test_bindless_images/vulkan_platform_windows.cpp
        ext/oneapi/test_bindless_images/vulkan_semaphore.cpp
    # <windows.h> defines macros a batch would hand to the sources after it.
    UNITY_SKIP ext/oneapi/test_bindless_images/shared_imports_windows.cpp
    KERNEL_SOURCES
        test_sycl/test_complex_functions.cpp
        test_sycl/test_groups.cpp
        test_sycl/test_library_complex.cpp
        test_sycl/test_library_math.cpp
        test_sycl/test_math.cpp
        test_sycl/test_programs.cpp
    GPU_SUITES Medium_Sycl Medium_SyclComplexFunctions Medium_SyclGroups Medium_SyclLibraryComplex
               Medium_SyclLibraryMath Medium_SyclMath)
