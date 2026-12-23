# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Adds the test folder of every module, the mirror of modules/, and that of every application.
# tests/package/ is a project of its own, built against the installed package.

# The clang++ that compiles the tests that hold kernels; empty when none can.
sushisycl_find_front_end(SUSHISYCL_KERNEL_FRONT_END)

sushisycl_module_folders(folders)
foreach(folder IN LISTS folders)
    add_subdirectory(${folder})
endforeach()

if(SY_BUILD_APPLICATIONS)
    add_subdirectory(applications/sushisycl_cxx)
endif()
