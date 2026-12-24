/**************************************************************************/
/* compile_driver_api.cpp                                                 */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiSYCL                               */
/*                https://github.com/SushiSystems/SushiSYCL               */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file compile_driver_api.cpp
 * @brief Compares the declarations of the driver's interface with NVIDIA's header.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/driver_api.hpp>

#include <type_traits>

static_assert(std::is_standard_layout_v<SushiSYCL::CudaBackend::CudaRowCopy>);

#if __has_include(<cuda.h>)

#include <cstddef>

#include <cuda.h>

using namespace SushiSYCL::CudaBackend;

static_assert(int{CU_FUNC_ATTRIBUTE_MAX_THREADS_PER_BLOCK} ==
              static_cast<int>(CudaFunctionAttribute::GroupItems));
static_assert(int{CU_FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES} ==
              static_cast<int>(CudaFunctionAttribute::PrivateBytes));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_THREADS_PER_BLOCK} ==
              static_cast<int>(CudaAttribute::GroupItems));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_X} ==
              static_cast<int>(CudaAttribute::GroupSizeX));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_Y} ==
              static_cast<int>(CudaAttribute::GroupSizeY));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_Z} ==
              static_cast<int>(CudaAttribute::GroupSizeZ));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_X} ==
              static_cast<int>(CudaAttribute::GroupCountX));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_Y} ==
              static_cast<int>(CudaAttribute::GroupCountY));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_Z} ==
              static_cast<int>(CudaAttribute::GroupCountZ));
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_SHARED_MEMORY_PER_BLOCK} ==
              static_cast<int>(CudaAttribute::LocalMemory));
static_assert(int{CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT} ==
              static_cast<int>(CudaAttribute::ComputeUnits));
static_assert(int{CU_DEVICE_ATTRIBUTE_INTEGRATED} == static_cast<int>(CudaAttribute::IsIntegrated));
static_assert(int{CU_DEVICE_ATTRIBUTE_L2_CACHE_SIZE} == static_cast<int>(CudaAttribute::CacheSize));
static_assert(int{CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MAJOR} ==
              static_cast<int>(CudaAttribute::ArchitectureMajor));
static_assert(int{CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MINOR} ==
              static_cast<int>(CudaAttribute::ArchitectureMinor));
static_assert(int{CU_DEVICE_ATTRIBUTE_MANAGED_MEMORY} ==
              static_cast<int>(CudaAttribute::HasManagedMemory));
static_assert(int{CU_DEVICE_ATTRIBUTE_HOST_NATIVE_ATOMIC_SUPPORTED} ==
              static_cast<int>(CudaAttribute::HasHostAtomics));
static_assert(int{CU_DEVICE_ATTRIBUTE_PAGEABLE_MEMORY_ACCESS} ==
              static_cast<int>(CudaAttribute::ReachesSystemMemory));
static_assert(int{CU_DEVICE_ATTRIBUTE_CONCURRENT_MANAGED_ACCESS} ==
              static_cast<int>(CudaAttribute::HasConcurrentAccess));
static_assert(int{CU_DEVICE_ATTRIBUTE_COOPERATIVE_LAUNCH} ==
              static_cast<int>(CudaAttribute::LaunchesTogether));
static_assert(int{CU_DEVICE_ATTRIBUTE_MEMORY_POOLS_SUPPORTED} ==
              static_cast<int>(CudaAttribute::HasMemoryPools));

static_assert(int{CUDA_ERROR_INVALID_VALUE} == K_ERROR_INVALID_VALUE);
static_assert(int{CUDA_ERROR_LAUNCH_TIMEOUT} == K_ERROR_LAUNCH_TIMEOUT);
static_assert(unsigned{CU_STREAM_NON_BLOCKING} == K_STREAM_NON_BLOCKING);
static_assert(unsigned{CU_EVENT_DEFAULT} == K_EVENT_TIMED);
static_assert(unsigned{CU_EVENT_DISABLE_TIMING} == K_EVENT_UNTIMED);
static_assert(CU_MEMHOSTALLOC_PORTABLE == K_HOST_PORTABLE);
static_assert(unsigned{CU_MEM_ATTACH_GLOBAL} == K_ATTACH_GLOBAL);
static_assert(int{CU_POINTER_ATTRIBUTE_MEMORY_TYPE} == K_POINTER_MEMORY_TYPE);
static_assert(unsigned{CU_MEMORYTYPE_HOST} == K_MEMORY_HOST);
static_assert(unsigned{CU_MEMORYTYPE_DEVICE} == K_MEMORY_DEVICE);
static_assert(int{CU_JIT_ERROR_LOG_BUFFER} == K_JIT_ERROR_LOG);
static_assert(int{CU_JIT_ERROR_LOG_BUFFER_SIZE_BYTES} == K_JIT_ERROR_LOG_SIZE);

static_assert(sizeof(std::array<std::uint8_t, 16>) == sizeof(CUuuid));
static_assert(sizeof(CudaRowCopy) == sizeof(CUDA_MEMCPY2D));
static_assert(offsetof(CudaRowCopy, source_type) == offsetof(CUDA_MEMCPY2D, srcMemoryType));
static_assert(offsetof(CudaRowCopy, source_host) == offsetof(CUDA_MEMCPY2D, srcHost));
static_assert(offsetof(CudaRowCopy, source_device) == offsetof(CUDA_MEMCPY2D, srcDevice));
static_assert(offsetof(CudaRowCopy, source_pitch) == offsetof(CUDA_MEMCPY2D, srcPitch));
static_assert(offsetof(CudaRowCopy, destination_type) == offsetof(CUDA_MEMCPY2D, dstMemoryType));
static_assert(offsetof(CudaRowCopy, destination_host) == offsetof(CUDA_MEMCPY2D, dstHost));
static_assert(offsetof(CudaRowCopy, destination_device) == offsetof(CUDA_MEMCPY2D, dstDevice));
static_assert(offsetof(CudaRowCopy, destination_pitch) == offsetof(CUDA_MEMCPY2D, dstPitch));
static_assert(offsetof(CudaRowCopy, width) == offsetof(CUDA_MEMCPY2D, WidthInBytes));
static_assert(offsetof(CudaRowCopy, height) == offsetof(CUDA_MEMCPY2D, Height));

#endif
