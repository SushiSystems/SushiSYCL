# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The code of the program is a library its tests link too; the entry points hold nothing else.
add_library(sushisycl_application_sushisycl_cxx STATIC compile_program.cpp)
target_include_directories(sushisycl_application_sushisycl_cxx
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(sushisycl_application_sushisycl_cxx
    PRIVATE sushisycl_module_driver sushisycl_module_host_target)
sushisycl_apply_build_policy(sushisycl_application_sushisycl_cxx)

add_executable(sushisycl_cxx main_linux.cpp main_windows.cpp)
target_link_libraries(sushisycl_cxx PRIVATE sushisycl_application_sushisycl_cxx)
sushisycl_apply_build_policy(sushisycl_cxx)
set_target_properties(sushisycl_cxx PROPERTIES
    OUTPUT_NAME "sushisycl++"
    RUNTIME_OUTPUT_DIRECTORY "${SUSHISYCL_DRIVER_FOLDER}")
