# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The code of the program is a library its tests link too; main.cpp holds nothing else.

set(modules
    SushiSYCL::SushiSYCL
    sushisycl_module_cuda
    sushisycl_module_enqueue_functions
    sushisycl_module_intel_descriptors
    sushisycl_module_shared_queue
    sushisycl_module_submission)

sushisycl_add_kernel_objects(sushisycl_application_benchmark_launch_kernels kernels ON_GPUS
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/kernel_paths.cpp"
    LINK ${modules}
    MODES 26)

add_library(sushisycl_application_benchmark_launch STATIC
    bare_cuda_path.cpp
    core_queue.cpp
    launch_timing.cpp
    run_options.cpp
    $<TARGET_OBJECTS:${kernels}>)
target_include_directories(sushisycl_application_benchmark_launch
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(sushisycl_application_benchmark_launch PUBLIC ${modules})
sushisycl_apply_build_policy(sushisycl_application_benchmark_launch)
# Only its tests and the program ask for it, and the kernels with it.
set_target_properties(sushisycl_application_benchmark_launch ${kernels} PROPERTIES
    EXCLUDE_FROM_ALL ON)

if(SY_BUILD_BENCHMARKS)
    add_executable(sy_bench_launch main.cpp)
    target_link_libraries(sy_bench_launch PRIVATE sushisycl_application_benchmark_launch)
    target_compile_definitions(sy_bench_launch PRIVATE "SY_BENCHMARK_BUILD=\"$<CONFIG>\"")
    sushisycl_apply_build_policy(sy_bench_launch)
    sushisycl_copy_runtime_files(sy_bench_launch)
    sushisycl_run_beside_the_runtime(sy_bench_launch)
endif()
