# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_application_tests(sushisycl_cxx
    SOURCES
        test_backend_devices.cpp
        test_compile_program.cpp
        test_printed_plugin_report.cpp)

# The tests load the plugins of the tree, as the program does for the word this-machine.
if(TARGET sy_sushisycl_cxx_tests)
    get_property(plugins GLOBAL PROPERTY SUSHISYCL_PLUGINS)
    add_dependencies(sy_sushisycl_cxx_tests ${plugins})
    target_link_libraries(sy_sushisycl_cxx_tests PRIVATE
        sushisycl_module_backend_interface sushisycl_module_device_architecture)
    target_compile_definitions(sy_sushisycl_cxx_tests PRIVATE
        SY_PLUGIN_FOLDER="${SUSHISYCL_PLUGIN_FOLDER}")
endif()

sushisycl_add_device_checks(sy_application_sushisycl_cxx_checks
    TARGETS nvidia_gpu_sm_86 amd_gpu_gfx1036 spir64
    LINK
        sushisycl_module_spec_headers
        sushisycl_module_target_amdgcn
        sushisycl_module_target_nvptx
        sushisycl_module_target_spirv
    SOURCES device_headers/compile_wchar.cpp)
