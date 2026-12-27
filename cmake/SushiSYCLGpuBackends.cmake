# SushiSYCLGpuBackends.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Names the vendor and the backend of a GPU target, for the tests that run once more on a GPU.

include_guard(GLOBAL)

# Sets <out_vendor> and <out_backend> to the vendor of the GPU target <target> and to the backend
# that runs its images.
function(sushisycl_backend_of_target target out_vendor out_backend)
    foreach(row IN ITEMS "nvidia_gpu_|nvidia|cuda" "amd_gpu_|amd|hip" "spir64|intel|level_zero")
        string(REPLACE "|" ";" parts "${row}")
        list(GET parts 0 prefix)
        if(target MATCHES "^${prefix}")
            list(GET parts 1 vendor)
            list(GET parts 2 backend)
            set(${out_vendor} ${vendor} PARENT_SCOPE)
            set(${out_backend} ${backend} PARENT_SCOPE)
            return()
        endif()
    endforeach()
    message(FATAL_ERROR "SY_GPU_TARGETS: no backend runs the target '${target}'.")
endfunction()
