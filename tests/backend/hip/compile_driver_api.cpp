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
 * @brief Compares the declarations of HIP's interface with AMD's header.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/driver_api.hpp>

#include <type_traits>

static_assert(std::is_standard_layout_v<SushiSYCL::HipBackend::HipDeviceProperties>);

#if __has_include(<hip/hip_runtime_api.h>)

#define __HIP_PLATFORM_AMD__ 1

#include <cstddef>

#include <hip/hip_runtime_api.h>

using namespace SushiSYCL::HipBackend;

static_assert(int{HIP_FUNC_ATTRIBUTE_MAX_THREADS_PER_BLOCK} ==
              static_cast<int>(HipFunctionAttribute::GroupItems));
static_assert(int{HIP_FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES} ==
              static_cast<int>(HipFunctionAttribute::PrivateBytes));
static_assert(int{hipDeviceAttributeConcurrentManagedAccess} ==
              static_cast<int>(HipAttribute::HasConcurrentAccess));
static_assert(int{hipDeviceAttributeCooperativeLaunch} ==
              static_cast<int>(HipAttribute::LaunchesTogether));
static_assert(int{hipDeviceAttributeHostNativeAtomicSupported} ==
              static_cast<int>(HipAttribute::HasHostAtomics));
static_assert(int{hipDeviceAttributeIntegrated} == static_cast<int>(HipAttribute::IsIntegrated));
static_assert(int{hipDeviceAttributeL2CacheSize} == static_cast<int>(HipAttribute::CacheSize));
static_assert(int{hipDeviceAttributeManagedMemory} ==
              static_cast<int>(HipAttribute::HasManagedMemory));
static_assert(int{hipDeviceAttributeMaxBlockDimX} == static_cast<int>(HipAttribute::GroupSizeX));
static_assert(int{hipDeviceAttributeMaxBlockDimY} == static_cast<int>(HipAttribute::GroupSizeY));
static_assert(int{hipDeviceAttributeMaxBlockDimZ} == static_cast<int>(HipAttribute::GroupSizeZ));
static_assert(int{hipDeviceAttributeMaxThreadsPerBlock} ==
              static_cast<int>(HipAttribute::GroupItems));
static_assert(int{hipDeviceAttributeMultiprocessorCount} ==
              static_cast<int>(HipAttribute::ComputeUnits));
static_assert(int{hipDeviceAttributePageableMemoryAccess} ==
              static_cast<int>(HipAttribute::ReachesSystemMemory));
static_assert(int{hipDeviceAttributeMaxSharedMemoryPerBlock} ==
              static_cast<int>(HipAttribute::LocalMemory));
static_assert(int{hipDeviceAttributeWarpSize} == static_cast<int>(HipAttribute::SubGroupSize));
static_assert(int{hipDeviceAttributeMemoryPoolsSupported} ==
              static_cast<int>(HipAttribute::HasMemoryPools));

static_assert(hipStreamNonBlocking == K_STREAM_NON_BLOCKING);
static_assert(hipEventDefault == K_EVENT_TIMED);
static_assert(hipEventDisableTiming == K_EVENT_UNTIMED);
static_assert(hipHostMallocPortable == K_HOST_PORTABLE);
static_assert(hipMemAttachGlobal == K_ATTACH_GLOBAL);
static_assert(int{hipMemcpyDefault} == K_COPY_BY_ADDRESS);

static_assert(sizeof(std::array<std::uint8_t, 16>) == sizeof(hipUUID));
static_assert(sizeof(HipDeviceProperties) == sizeof(hipDeviceProp_tR0600));
static_assert(alignof(HipDeviceProperties) == alignof(hipDeviceProp_tR0600));
static_assert(offsetof(HipDeviceProperties, architecture) ==
              offsetof(hipDeviceProp_tR0600, gcnArchName));

#endif
