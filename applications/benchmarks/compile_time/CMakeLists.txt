# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The code of the program is a library its tests link too; main.cpp holds nothing else.

add_library(sushisycl_application_benchmark_compile_time STATIC
    command_words_linux.cpp
    command_words_windows.cpp
    compile_case.cpp
    compile_database.cpp
    compile_timing.cpp
    processor_clock_linux.cpp
    processor_clock_windows.cpp
    run_options.cpp)
target_include_directories(sushisycl_application_benchmark_compile_time
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(sushisycl_application_benchmark_compile_time PUBLIC sushisycl_module_driver)
sushisycl_apply_build_policy(sushisycl_application_benchmark_compile_time)
set_target_properties(sushisycl_application_benchmark_compile_time PROPERTIES EXCLUDE_FROM_ALL ON)

if(SY_BUILD_BENCHMARKS)
    sushisycl_driver_path(driver)
    add_executable(sy_bench_compile_time main.cpp)
    target_link_libraries(sy_bench_compile_time
        PRIVATE sushisycl_application_benchmark_compile_time)
    target_compile_definitions(sy_bench_compile_time PRIVATE
        "SY_BENCHMARK_TREE=\"${CMAKE_BINARY_DIR}\""
        "SY_BENCHMARK_DRIVER=\"${driver}\""
        "SY_BENCHMARK_FRONT_END=\"${SUSHISYCL_KERNEL_FRONT_END}\"")
    add_dependencies(sy_bench_compile_time sushisycl_cxx)
    sushisycl_apply_build_policy(sy_bench_compile_time)
    sushisycl_run_beside_the_runtime(sy_bench_compile_time)
endif()
