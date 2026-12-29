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

#include <SushiSYCL/cuda_interface/external_descriptions.hpp>
#include <hip/hip_runtime_api.h>

#include "backend/same_call.hpp"

using namespace SushiSYCL::HipBackend;
using namespace SushiSYCL::CudaInterface;

static_assert(int{HIP_FUNC_ATTRIBUTE_MAX_THREADS_PER_BLOCK} ==
              static_cast<int>(FunctionAttribute::GroupItems));
static_assert(int{HIP_FUNC_ATTRIBUTE_SHARED_SIZE_BYTES} ==
              static_cast<int>(FunctionAttribute::LocalBytes));
static_assert(int{HIP_FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES} ==
              static_cast<int>(FunctionAttribute::PrivateBytes));
static_assert(int{hipDeviceAttributeEccEnabled} ==
              static_cast<int>(HipAttribute::CorrectsErrors));
static_assert(int{hipDeviceAttributeClockRate} == static_cast<int>(HipAttribute::ClockRate));
static_assert(int{hipDeviceAttributeMemoryClockRate} ==
              static_cast<int>(HipAttribute::MemoryClockRate));
static_assert(int{hipDeviceAttributeMemoryBusWidth} ==
              static_cast<int>(HipAttribute::MemoryBusWidth));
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

static_assert(int{hipDevP2PAttrNativeAtomicSupported} == K_PEER_ATOMICS);

static_assert(sizeof(MemoryHandleDescription) == sizeof(hipExternalMemoryHandleDesc));
static_assert(offsetof(MemoryHandleDescription, object) ==
              offsetof(hipExternalMemoryHandleDesc, handle));
static_assert(offsetof(MemoryHandleDescription, size) ==
              offsetof(hipExternalMemoryHandleDesc, size));
static_assert(offsetof(MemoryHandleDescription, flags) ==
              offsetof(hipExternalMemoryHandleDesc, flags));
static_assert(offsetof(NtObject, name) == offsetof(hipExternalMemoryHandleDesc, handle.win32.name) -
                                              offsetof(hipExternalMemoryHandleDesc, handle));
static_assert(sizeof(MemoryPartDescription) == sizeof(hipExternalMemoryBufferDesc));
static_assert(offsetof(MemoryPartDescription, size) == offsetof(hipExternalMemoryBufferDesc, size));
static_assert(sizeof(SemaphoreHandleDescription) == sizeof(hipExternalSemaphoreHandleDesc));
static_assert(offsetof(SemaphoreHandleDescription, object) ==
              offsetof(hipExternalSemaphoreHandleDesc, handle));
static_assert(offsetof(SemaphoreHandleDescription, flags) ==
              offsetof(hipExternalSemaphoreHandleDesc, flags));
static_assert(sizeof(SemaphoreUse) == sizeof(hipExternalSemaphoreWaitParams));
static_assert(offsetof(SemaphoreUse, value) ==
              offsetof(hipExternalSemaphoreWaitParams, params.fence.value));
static_assert(offsetof(SemaphoreUse, flags) == offsetof(hipExternalSemaphoreWaitParams, flags));
static_assert(sizeof(SemaphoreUse) == sizeof(hipExternalSemaphoreSignalParams));
static_assert(offsetof(SemaphoreUse, value) ==
              offsetof(hipExternalSemaphoreSignalParams, params.fence.value));
static_assert(offsetof(SemaphoreUse, flags) == offsetof(hipExternalSemaphoreSignalParams, flags));

static_assert(SameCall<decltype(HipApi::init), decltype(&hipInit)>::value);
static_assert(
    SameCall<decltype(HipApi::get_version), decltype(&hipRuntimeGetVersion)>::value);
static_assert(SameCall<decltype(HipApi::get_error_name), decltype(&hipDrvGetErrorName)>::value);
static_assert(SameCall<decltype(HipApi::get_error_string), decltype(&hipDrvGetErrorString)>::value);
static_assert(SameCall<decltype(HipApi::device_get_count), decltype(&hipGetDeviceCount)>::value);
static_assert(SameCall<decltype(HipApi::device_get_name), decltype(&hipDeviceGetName)>::value);
static_assert(SameCall<decltype(HipApi::device_total_mem), decltype(&hipDeviceTotalMem)>::value);
static_assert(
    SameCall<decltype(HipApi::device_get_attribute), decltype(&hipDeviceGetAttribute)>::value);
static_assert(SameCall<decltype(HipApi::device_get_uuid), decltype(&hipDeviceGetUuid)>::value);
static_assert(
    SameCall<decltype(HipApi::device_get_pci_bus_id), decltype(&hipDeviceGetPCIBusId)>::value);
static_assert(SameCall<decltype(HipApi::get_device_properties),
                       decltype(&hipGetDevicePropertiesR0600)>::value);
static_assert(SameCall<decltype(HipApi::get_device), decltype(&hipGetDevice)>::value);
static_assert(SameCall<decltype(HipApi::set_device), decltype(&hipSetDevice)>::value);
static_assert(
    SameCall<decltype(HipApi::stream_create), decltype(&hipStreamCreateWithFlags)>::value);
static_assert(SameCall<decltype(HipApi::stream_destroy), decltype(&hipStreamDestroy)>::value);
static_assert(
    SameCall<decltype(HipApi::stream_synchronize), decltype(&hipStreamSynchronize)>::value);
static_assert(SameCall<decltype(HipApi::stream_wait_event), decltype(&hipStreamWaitEvent)>::value);
static_assert(
    SameCall<decltype(HipApi::stream_write_value_32), decltype(&hipStreamWriteValue32)>::value);
static_assert(SameCall<decltype(HipApi::event_create), decltype(&hipEventCreateWithFlags)>::value);
static_assert(SameCall<decltype(HipApi::event_destroy), decltype(&hipEventDestroy)>::value);
static_assert(SameCall<decltype(HipApi::event_record), decltype(&hipEventRecord)>::value);
static_assert(SameCall<decltype(HipApi::event_query), decltype(&hipEventQuery)>::value);
static_assert(SameCall<decltype(HipApi::event_synchronize), decltype(&hipEventSynchronize)>::value);
static_assert(
    SameCall<decltype(HipApi::event_elapsed_time), decltype(&hipEventElapsedTime)>::value);
static_assert(SameCall<decltype(HipApi::mem_get_info), decltype(&hipMemGetInfo)>::value);
static_assert(
    SameCall<decltype(HipApi::mem_alloc),
             decltype(static_cast<hipError_t (*)(void**, std::size_t)>(&hipMalloc))>::value);
static_assert(SameCall<decltype(HipApi::mem_alloc_managed),
                       decltype(static_cast<hipError_t (*)(void**, std::size_t, unsigned)>(
                           &hipMallocManaged))>::value);
static_assert(SameCall<decltype(HipApi::mem_free), decltype(&hipFree)>::value);
static_assert(SameCall<decltype(HipApi::mem_host_alloc),
                       decltype(static_cast<hipError_t (*)(void**, std::size_t, unsigned)>(
                           &hipHostMalloc))>::value);
static_assert(SameCall<decltype(HipApi::mem_free_host), decltype(&hipHostFree)>::value);
static_assert(SameCall<decltype(HipApi::mem_alloc_async),
                       decltype(static_cast<hipError_t (*)(void**, std::size_t, hipStream_t)>(
                           &hipMallocAsync))>::value);
static_assert(SameCall<decltype(HipApi::mem_free_async), decltype(&hipFreeAsync)>::value);
static_assert(SameCall<decltype(HipApi::memcpy_async), decltype(&hipMemcpyAsync)>::value);
static_assert(SameCall<decltype(HipApi::memcpy_2d_async), decltype(&hipMemcpy2DAsync)>::value);
static_assert(SameCall<decltype(HipApi::memset_d8_async), decltype(&hipMemsetD8Async)>::value);
static_assert(SameCall<decltype(HipApi::memset_d16_async), decltype(&hipMemsetD16Async)>::value);
static_assert(SameCall<decltype(HipApi::memset_d32_async), decltype(&hipMemsetD32Async)>::value);
static_assert(SameCall<decltype(HipApi::module_load_data), decltype(&hipModuleLoadData)>::value);
static_assert(SameCall<decltype(HipApi::module_unload), decltype(&hipModuleUnload)>::value);
static_assert(
    SameCall<decltype(HipApi::module_get_function), decltype(&hipModuleGetFunction)>::value);
static_assert(
    SameCall<decltype(HipApi::func_get_attribute), decltype(&hipFuncGetAttribute)>::value);
static_assert(SameCall<decltype(HipApi::launch_kernel), decltype(&hipModuleLaunchKernel)>::value);
static_assert(SameCall<decltype(HipApi::launch_cooperative_kernel),
                       decltype(&hipModuleLaunchCooperativeKernel)>::value);
static_assert(SameCall<decltype(HipApi::occupancy_max_active_blocks),
                       decltype(&hipModuleOccupancyMaxActiveBlocksPerMultiprocessor)>::value);
static_assert(
    SameCall<decltype(HipApi::import_external_memory), decltype(&hipImportExternalMemory)>::value);
static_assert(SameCall<decltype(HipApi::external_memory_get_mapped_buffer),
                       decltype(&hipExternalMemoryGetMappedBuffer)>::value);
static_assert(SameCall<decltype(HipApi::destroy_external_memory),
                       decltype(&hipDestroyExternalMemory)>::value);
static_assert(SameCall<decltype(HipApi::import_external_semaphore),
                       decltype(&hipImportExternalSemaphore)>::value);
static_assert(SameCall<decltype(HipApi::wait_external_semaphores),
                       decltype(&hipWaitExternalSemaphoresAsync)>::value);
static_assert(SameCall<decltype(HipApi::signal_external_semaphores),
                       decltype(&hipSignalExternalSemaphoresAsync)>::value);
static_assert(SameCall<decltype(HipApi::destroy_external_semaphore),
                       decltype(&hipDestroyExternalSemaphore)>::value);
static_assert(
    SameCall<decltype(HipApi::device_can_access_peer), decltype(&hipDeviceCanAccessPeer)>::value);
static_assert(SameCall<decltype(HipApi::device_get_p2p_attribute),
                       decltype(&hipDeviceGetP2PAttribute)>::value);
static_assert(
    SameCall<decltype(HipApi::enable_peer_access), decltype(&hipDeviceEnablePeerAccess)>::value);
static_assert(
    SameCall<decltype(HipApi::disable_peer_access), decltype(&hipDeviceDisablePeerAccess)>::value);

static_assert(sizeof(HipKernelNode) == sizeof(hipKernelNodeParams));
static_assert(offsetof(HipKernelNode, extra) == offsetof(hipKernelNodeParams, extra));
static_assert(offsetof(HipKernelNode, function) == offsetof(hipKernelNodeParams, func));
static_assert(offsetof(HipKernelNode, counts) == offsetof(hipKernelNodeParams, gridDim));
static_assert(offsetof(HipKernelNode, parameters) == offsetof(hipKernelNodeParams, kernelParams));
static_assert(offsetof(HipKernelNode, shared_bytes) ==
              offsetof(hipKernelNodeParams, sharedMemBytes));
static_assert(sizeof(HipCopyNode) == sizeof(hipMemcpy3DParms));
static_assert(offsetof(HipCopyNode, source.position) == offsetof(hipMemcpy3DParms, srcPos));
static_assert(offsetof(HipCopyNode, source.pointer) == offsetof(hipMemcpy3DParms, srcPtr));
static_assert(offsetof(HipCopyNode, destination) == offsetof(hipMemcpy3DParms, dstArray));
static_assert(offsetof(HipCopyNode, destination.pointer) == offsetof(hipMemcpy3DParms, dstPtr));
static_assert(offsetof(HipCopyNode, extent) == offsetof(hipMemcpy3DParms, extent));
static_assert(offsetof(HipCopyNode, kind) == offsetof(hipMemcpy3DParms, kind));
static_assert(sizeof(HipSetNode) == sizeof(hipMemsetParams));
static_assert(offsetof(HipSetNode, element_size) == offsetof(hipMemsetParams, elementSize));
static_assert(offsetof(HipSetNode, height) == offsetof(hipMemsetParams, height));
static_assert(offsetof(HipSetNode, pitch) == offsetof(hipMemsetParams, pitch));
static_assert(offsetof(HipSetNode, value) == offsetof(hipMemsetParams, value));
static_assert(offsetof(HipSetNode, width) == offsetof(hipMemsetParams, width));

static_assert(SameCall<decltype(HipApi::graph_create), decltype(&hipGraphCreate)>::value);
static_assert(SameCall<decltype(HipApi::graph_destroy), decltype(&hipGraphDestroy)>::value);
static_assert(
    SameCall<decltype(HipApi::graph_add_empty_node), decltype(&hipGraphAddEmptyNode)>::value);
static_assert(
    SameCall<decltype(HipApi::graph_add_kernel_node), decltype(&hipGraphAddKernelNode)>::value);
static_assert(
    SameCall<decltype(HipApi::graph_add_memcpy_node), decltype(&hipGraphAddMemcpyNode)>::value);
static_assert(
    SameCall<decltype(HipApi::graph_add_memset_node), decltype(&hipGraphAddMemsetNode)>::value);
static_assert(SameCall<decltype(HipApi::graph_instantiate), decltype(&hipGraphInstantiateWithFlags)>::value);
static_assert(SameCall<decltype(HipApi::graph_exec_kernel_node_set_params),
                       decltype(&hipGraphExecKernelNodeSetParams)>::value);
static_assert(SameCall<decltype(HipApi::graph_exec_memset_node_set_params),
                       decltype(&hipGraphExecMemsetNodeSetParams)>::value);
static_assert(SameCall<decltype(HipApi::graph_launch), decltype(&hipGraphLaunch)>::value);
static_assert(
    SameCall<decltype(HipApi::graph_exec_destroy), decltype(&hipGraphExecDestroy)>::value);
static_assert(SameCall<decltype(HipApi::graph_add_memcpy_node_1d),
                       decltype(&hipGraphAddMemcpyNode1D)>::value);
static_assert(SameCall<decltype(HipApi::graph_exec_memcpy_node_set_params_1d),
                       decltype(&hipGraphExecMemcpyNodeSetParams1D)>::value);

#endif
