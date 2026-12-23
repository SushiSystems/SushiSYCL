# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

if(SUSHISYCL_KERNEL_FRONT_END)
    # One source, compiled through sushisycl++ in the oldest and the newest language mode.
    set(kernel_libraries "")
    foreach(mode IN ITEMS 17 26)
        set(library sy_host_kernel_cxx${mode})
        add_library(${library} OBJECT host_kernel.cpp)
        set_target_properties(${library} PROPERTIES CXX_STANDARD ${mode})
        target_compile_definitions(${library} PRIVATE SY_LANGUAGE_MODE=${mode})
        sushisycl_apply_build_policy(${library})
        sushisycl_compile_kernels(${library}
            FRONT_END "${SUSHISYCL_KERNEL_FRONT_END}" TARGETS host)
        list(APPEND kernel_libraries ${library})
    endforeach()
    sushisycl_add_module_tests(
        MODULE host_target
        LINK ${kernel_libraries}
        SOURCES
            test_host_target/test_kernels.cpp
            test_host_target/test_table_entry.cpp)
else()
    sushisycl_add_module_tests(
        MODULE host_target
        SOURCES test_host_target/test_table_entry.cpp)
endif()
