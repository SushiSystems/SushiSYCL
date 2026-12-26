# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module_tests(
    MODULE level_zero
    LINK
        sushisycl_module_device_architecture
        sushisycl_module_device_info
        sushisycl_module_graph
        sushisycl_module_intel_device_info
        sushisycl_module_logging
        sushisycl_module_runtime_root
        sushisycl_module_target_spirv
    SOURCES
        compile_driver_api.cpp
        compile_level_zero_status.cpp
        test_level_zero_backend/test_devices.cpp
        test_level_zero_backend/test_graphs.cpp
        test_level_zero_backend/test_imports.cpp
        test_level_zero_backend/test_markers.cpp
        test_level_zero_backend/test_plugin.cpp
        test_level_zero_backend/test_streams.cpp
        test_level_zero_library.cpp
        test_usable_spirv.cpp)

# The test of the plugin loads the built library, as the runtime does.
add_dependencies(sy_level_zero_tests sushisycl_backend_level_zero)
target_compile_definitions(sy_level_zero_tests PRIVATE
    SY_PLUGIN_FOLDER="$<TARGET_FILE_DIR:sushisycl_backend_level_zero>")

# A machine with the Level Zero headers compares the declarations with them.
find_path(SY_LEVEL_ZERO_INCLUDE_DIR level_zero/ze_api.h HINTS ENV LEVEL_ZERO_V1_SDK_PATH
          PATH_SUFFIXES include)
mark_as_advanced(SY_LEVEL_ZERO_INCLUDE_DIR)
if(SY_LEVEL_ZERO_INCLUDE_DIR)
    # A folder of the system, so the vendor's header is not held to this project's warnings.
    set_property(SOURCE compile_driver_api.cpp APPEND PROPERTY
        COMPILE_OPTIONS "-isystem${SY_LEVEL_ZERO_INCLUDE_DIR}")
endif()
