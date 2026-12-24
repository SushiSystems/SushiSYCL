# SushiSYCLOptions.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Declares every option a person or the CLI sets. Included before project().

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(SY_IS_TOP_LEVEL ON)
else()
    set(SY_IS_TOP_LEVEL OFF)
endif()

option(SY_BUILD_TESTS "Build the test programs" ${SY_IS_TOP_LEVEL})
option(SY_HEADER_CHECKS "Compile every public header alone in a unit of its own" OFF)
option(SY_BUILD_BENCHMARKS "Build the benchmark programs beside the tests" OFF)
option(SY_BUILD_APPLICATIONS "Build the programs under applications/" ${SY_IS_TOP_LEVEL})
option(SY_INSTALL "Add the install rules and the package files" ON)

# The clang++ that compiles the sources with kernels; empty takes the compiler of the tree when it can.
set(SY_FRONT_END "" CACHE FILEPATH "clang++ 23 or later that compiles the sources with kernels")

# What sushisycl++ finds the vendors' tools by; sushisycl.toml beside it holds both.
set(SY_NVIDIA_TOOLS "" CACHE PATH "Folder with bin/ptxas and nvvm/libdevice, such as a CUDA toolkit")
set(SY_AMD_TOOLS "" CACHE PATH "The lib/llvm folder of a ROCm")

# The GPUs the tests with kernels are compiled for beside the host, such as nvidia_gpu_sm_86.
set(SY_GPU_TARGETS "" CACHE STRING "GPU targets of the tests with kernels, separated by ;")

# address: AddressSanitizer with UndefinedBehaviorSanitizer; thread: ThreadSanitizer.
set(SY_SANITIZE "" CACHE STRING "Sanitizer build: empty, address or thread")
set_property(CACHE SY_SANITIZE PROPERTY STRINGS "" address thread)
