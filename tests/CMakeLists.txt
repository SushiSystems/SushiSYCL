# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Adds the test folder of every module, the mirror of modules/, and that of every application.
# tests/package/ is a project of its own, built against the installed package.

sushisycl_module_folders(folders)
foreach(folder IN LISTS folders)
    add_subdirectory(${folder})
endforeach()

if(SY_BUILD_APPLICATIONS)
    add_subdirectory(applications/sushisycl_cxx)
    add_subdirectory(applications/benchmarks/compile_time)
    if(SUSHISYCL_KERNEL_FRONT_END)
        add_subdirectory(applications/benchmarks/launch)
    endif()
endif()
