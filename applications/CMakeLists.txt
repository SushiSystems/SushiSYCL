# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Adds every program folder.

add_subdirectory(sushisycl_cxx)
if(SUSHISYCL_KERNEL_FRONT_END)
    add_subdirectory(benchmarks)
endif()
