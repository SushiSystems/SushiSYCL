# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME dynamic_library TIER foundation INTERNAL
    SOURCES
        dynamic_library_linux.cpp
        dynamic_library_windows.cpp
        library_location_linux.cpp
        library_location_windows.cpp)
target_link_libraries(sushisycl_module_dynamic_library PRIVATE ${CMAKE_DL_LIBS})
