# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The code of the program is a library its tests link too; the entry points hold nothing else.
add_library(sushisycl_application_sushisycl_cxx STATIC compile_program.cpp)
target_include_directories(sushisycl_application_sushisycl_cxx
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(sushisycl_application_sushisycl_cxx
    PUBLIC
        sushisycl_module_driver
    PRIVATE
        sushisycl_module_amdgcn_target
        sushisycl_module_host_target
        sushisycl_module_nvptx_target
        sushisycl_module_spirv_target)
sushisycl_apply_build_policy(sushisycl_application_sushisycl_cxx)

add_executable(sushisycl_cxx main_linux.cpp main_windows.cpp)
target_link_libraries(sushisycl_cxx PRIVATE sushisycl_application_sushisycl_cxx)
sushisycl_apply_build_policy(sushisycl_cxx)
set_target_properties(sushisycl_cxx PROPERTIES
    OUTPUT_NAME "sushisycl++"
    EXPORT_NAME Compiler
    RUNTIME_OUTPUT_DIRECTORY "${SUSHISYCL_DRIVER_FOLDER}")

# What device passes read before the headers of the system, in a folder beside the program.
configure_file(device_headers/wchar.h
    "${SUSHISYCL_DRIVER_FOLDER}/sushisycl_device_headers/wchar.h" COPYONLY)

# What the program finds its tools by, in the build tree and, copied, where it is installed.
file(CONFIGURE OUTPUT "${SUSHISYCL_DRIVER_FOLDER}/sushisycl.toml" CONTENT
"# Read by sushisycl++ in the folder it lies in; the variables SY_FRONT_END, SY_NVIDIA_TOOLS and
# SY_AMD_TOOLS come before it.
format_version = 1
front_end = '@SY_FRONT_END@'
nvidia_tools = '@SY_NVIDIA_TOOLS@'
amd_tools = '@SY_AMD_TOOLS@'
" @ONLY)
