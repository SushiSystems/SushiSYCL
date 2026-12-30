# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The code of the program is a library its tests link too; the entry points hold nothing else.
add_library(sushisycl_application_sushisycl_cxx STATIC
    backend_devices.cpp
    compile_program.cpp
    printed_plugin_report.cpp)
target_include_directories(sushisycl_application_sushisycl_cxx
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(sushisycl_application_sushisycl_cxx
    PUBLIC
        sushisycl_module_driver
        sushisycl_module_plugin_loader
    PRIVATE
        sushisycl_module_amdgcn_target
        sushisycl_module_backend_interface
        sushisycl_module_device_architecture
        sushisycl_module_host_target
        sushisycl_module_nvptx_target
        sushisycl_module_spirv_target
        sushisycl_module_status)
sushisycl_apply_build_policy(sushisycl_application_sushisycl_cxx)

add_executable(sushisycl_cxx main_linux.cpp main_windows.cpp)
target_link_libraries(sushisycl_cxx PRIVATE sushisycl_application_sushisycl_cxx)
sushisycl_apply_build_policy(sushisycl_cxx)
set_target_properties(sushisycl_cxx PROPERTIES
    OUTPUT_NAME "sushisycl++"
    EXPORT_NAME Compiler
    RUNTIME_OUTPUT_DIRECTORY "${SUSHISYCL_DRIVER_FOLDER}")

# What device passes read before the headers of the system, in a folder beside the program.
foreach(header IN ITEMS cmath complex wchar.h)
    configure_file(device_headers/${header}
        "${SUSHISYCL_DRIVER_FOLDER}/sushisycl_device_headers/${header}" COPYONLY)
endforeach()

# What the program finds its tools and the runtime's plugins by in the build tree.
sushisycl_write_driver_settings("${SUSHISYCL_DRIVER_FOLDER}/sushisycl.toml"
    "${SUSHISYCL_PLUGIN_FOLDER}")
