# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# One folder per scenario benchmark, each listed in README.md.

add_subdirectory(compile_time)
if(SUSHISYCL_KERNEL_FRONT_END)
    add_subdirectory(launch)
endif()
