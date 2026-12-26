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

#include <SushiSYCL/cuda_interface/driver_status.hpp>
#include <SushiSYCL/cuda_interface/external_descriptions.hpp>
#include <cuda.h>

#include "backend/same_call.hpp"

using namespace SushiSYCL::CudaBackend;
using namespace SushiSYCL::CudaInterface;

static_assert(int{CU_FUNC_ATTRIBUTE_MAX_THREADS_PER_BLOCK} ==
              static_cast<int>(FunctionAttribute::GroupItems));
static_assert(int{CU_FUNC_ATTRIBUTE_SHARED_SIZE_BYTES} ==
              static_cast<int>(FunctionAttribute::LocalBytes));
static_assert(int{CU_FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES} ==
              static_cast<int>(FunctionAttribute::PrivateBytes));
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
static_assert(int{CU_DEVICE_ATTRIBUTE_MAX_SHARED_MEMORY_PER_BLOCK_OPTIN} ==
              static_cast<int>(CudaAttribute::LocalMemory));
static_assert(int{CU_DEVICE_ATTRIBUTE_RESERVED_SHARED_MEMORY_PER_BLOCK} ==
              static_cast<int>(CudaAttribute::DriverLocalMemory));
static_assert(int{CU_FUNC_ATTRIBUTE_MAX_DYNAMIC_SHARED_SIZE_BYTES} == K_DYNAMIC_LOCAL_BYTES);
static_assert(int{CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT} ==
              static_cast<int>(CudaAttribute::ComputeUnits));
static_assert(int{CU_DEVICE_ATTRIBUTE_ECC_ENABLED} ==
              static_cast<int>(CudaAttribute::CorrectsErrors));
static_assert(int{CU_DEVICE_ATTRIBUTE_CLOCK_RATE} == static_cast<int>(CudaAttribute::ClockRate));
static_assert(int{CU_DEVICE_ATTRIBUTE_MEMORY_CLOCK_RATE} ==
              static_cast<int>(CudaAttribute::MemoryClockRate));
static_assert(int{CU_DEVICE_ATTRIBUTE_GLOBAL_MEMORY_BUS_WIDTH} ==
              static_cast<int>(CudaAttribute::MemoryBusWidth));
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
static_assert(int{CUDA_ERROR_LAUNCH_TIMEOUT} == K_LAUNCH_TIMEOUT);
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

static_assert(int{CU_DEVICE_ATTRIBUTE_TIMELINE_SEMAPHORE_INTEROP_SUPPORTED} ==
              static_cast<int>(CudaAttribute::CountsForVulkan));
static_assert(int{CU_DEVICE_P2P_ATTRIBUTE_NATIVE_ATOMIC_SUPPORTED} ==
              K_PEER_ATOMICS);

static_assert(sizeof(MemoryHandleDescription) == sizeof(CUDA_EXTERNAL_MEMORY_HANDLE_DESC));
static_assert(offsetof(MemoryHandleDescription, object) ==
              offsetof(CUDA_EXTERNAL_MEMORY_HANDLE_DESC, handle));
static_assert(offsetof(MemoryHandleDescription, size) ==
              offsetof(CUDA_EXTERNAL_MEMORY_HANDLE_DESC, size));
static_assert(offsetof(MemoryHandleDescription, flags) ==
              offsetof(CUDA_EXTERNAL_MEMORY_HANDLE_DESC, flags));
static_assert(offsetof(NtObject, name) ==
              offsetof(CUDA_EXTERNAL_MEMORY_HANDLE_DESC, handle.win32.name) -
                  offsetof(CUDA_EXTERNAL_MEMORY_HANDLE_DESC, handle));
static_assert(sizeof(MemoryPartDescription) == sizeof(CUDA_EXTERNAL_MEMORY_BUFFER_DESC));
static_assert(offsetof(MemoryPartDescription, size) ==
              offsetof(CUDA_EXTERNAL_MEMORY_BUFFER_DESC, size));
static_assert(sizeof(SemaphoreHandleDescription) == sizeof(CUDA_EXTERNAL_SEMAPHORE_HANDLE_DESC));
static_assert(offsetof(SemaphoreHandleDescription, object) ==
              offsetof(CUDA_EXTERNAL_SEMAPHORE_HANDLE_DESC, handle));
static_assert(offsetof(SemaphoreHandleDescription, flags) ==
              offsetof(CUDA_EXTERNAL_SEMAPHORE_HANDLE_DESC, flags));
static_assert(sizeof(SemaphoreUse) == sizeof(CUDA_EXTERNAL_SEMAPHORE_WAIT_PARAMS));
static_assert(offsetof(SemaphoreUse, value) ==
              offsetof(CUDA_EXTERNAL_SEMAPHORE_WAIT_PARAMS, params.fence.value));
static_assert(offsetof(SemaphoreUse, flags) ==
              offsetof(CUDA_EXTERNAL_SEMAPHORE_WAIT_PARAMS, flags));
static_assert(sizeof(SemaphoreUse) == sizeof(CUDA_EXTERNAL_SEMAPHORE_SIGNAL_PARAMS));
static_assert(offsetof(SemaphoreUse, value) ==
              offsetof(CUDA_EXTERNAL_SEMAPHORE_SIGNAL_PARAMS, params.fence.value));
static_assert(offsetof(SemaphoreUse, flags) ==
              offsetof(CUDA_EXTERNAL_SEMAPHORE_SIGNAL_PARAMS, flags));

static_assert(SameCall<decltype(CudaApi::init), decltype(&cuInit)>::value);
static_assert(
    SameCall<decltype(CudaApi::get_version), decltype(&cuDriverGetVersion)>::value);
static_assert(SameCall<decltype(CudaApi::get_error_name), decltype(&cuGetErrorName)>::value);
static_assert(SameCall<decltype(CudaApi::get_error_string), decltype(&cuGetErrorString)>::value);
static_assert(SameCall<decltype(CudaApi::device_get_count), decltype(&cuDeviceGetCount)>::value);
static_assert(SameCall<decltype(CudaApi::device_get), decltype(&cuDeviceGet)>::value);
static_assert(SameCall<decltype(CudaApi::device_get_name), decltype(&cuDeviceGetName)>::value);
static_assert(SameCall<decltype(CudaApi::device_total_mem), decltype(&cuDeviceTotalMem)>::value);
static_assert(
    SameCall<decltype(CudaApi::device_get_attribute), decltype(&cuDeviceGetAttribute)>::value);
static_assert(SameCall<decltype(CudaApi::device_get_uuid), decltype(&cuDeviceGetUuid)>::value);
static_assert(
    SameCall<decltype(CudaApi::device_get_pci_bus_id), decltype(&cuDeviceGetPCIBusId)>::value);
static_assert(SameCall<decltype(CudaApi::primary_context_retain),
                       decltype(&cuDevicePrimaryCtxRetain)>::value);
static_assert(SameCall<decltype(CudaApi::primary_context_release),
                       decltype(&cuDevicePrimaryCtxRelease)>::value);
static_assert(SameCall<decltype(CudaApi::context_get_current), decltype(&cuCtxGetCurrent)>::value);
static_assert(SameCall<decltype(CudaApi::context_set_current), decltype(&cuCtxSetCurrent)>::value);
static_assert(SameCall<decltype(CudaApi::stream_create), decltype(&cuStreamCreate)>::value);
static_assert(SameCall<decltype(CudaApi::stream_destroy), decltype(&cuStreamDestroy)>::value);
static_assert(
    SameCall<decltype(CudaApi::stream_synchronize), decltype(&cuStreamSynchronize)>::value);
static_assert(SameCall<decltype(CudaApi::stream_wait_event), decltype(&cuStreamWaitEvent)>::value);
static_assert(SameCall<decltype(CudaApi::event_create), decltype(&cuEventCreate)>::value);
static_assert(SameCall<decltype(CudaApi::event_destroy), decltype(&cuEventDestroy)>::value);
static_assert(SameCall<decltype(CudaApi::event_record), decltype(&cuEventRecord)>::value);
static_assert(SameCall<decltype(CudaApi::event_query), decltype(&cuEventQuery)>::value);
static_assert(SameCall<decltype(CudaApi::event_synchronize), decltype(&cuEventSynchronize)>::value);
static_assert(
    SameCall<decltype(CudaApi::event_elapsed_time), decltype(&cuEventElapsedTime)>::value);
static_assert(SameCall<decltype(CudaApi::mem_get_info), decltype(&cuMemGetInfo)>::value);
static_assert(SameCall<decltype(CudaApi::mem_alloc), decltype(&cuMemAlloc)>::value);
static_assert(SameCall<decltype(CudaApi::mem_alloc_managed), decltype(&cuMemAllocManaged)>::value);
static_assert(SameCall<decltype(CudaApi::mem_free), decltype(&cuMemFree)>::value);
static_assert(SameCall<decltype(CudaApi::mem_host_alloc), decltype(&cuMemHostAlloc)>::value);
static_assert(SameCall<decltype(CudaApi::mem_free_host), decltype(&cuMemFreeHost)>::value);
static_assert(SameCall<decltype(CudaApi::mem_alloc_async), decltype(&cuMemAllocAsync)>::value);
static_assert(SameCall<decltype(CudaApi::mem_free_async), decltype(&cuMemFreeAsync)>::value);
static_assert(
    SameCall<decltype(CudaApi::pointer_get_attribute), decltype(&cuPointerGetAttribute)>::value);
static_assert(SameCall<decltype(CudaApi::memcpy_async), decltype(&cuMemcpyAsync)>::value);
static_assert(SameCall<decltype(CudaApi::memcpy_2d_async), decltype(&cuMemcpy2DAsync)>::value);
static_assert(SameCall<decltype(CudaApi::memset_d8_async), decltype(&cuMemsetD8Async)>::value);
static_assert(SameCall<decltype(CudaApi::memset_d16_async), decltype(&cuMemsetD16Async)>::value);
static_assert(SameCall<decltype(CudaApi::memset_d32_async), decltype(&cuMemsetD32Async)>::value);
static_assert(
    SameCall<decltype(CudaApi::module_load_data_ex), decltype(&cuModuleLoadDataEx)>::value);
static_assert(SameCall<decltype(CudaApi::module_unload), decltype(&cuModuleUnload)>::value);
static_assert(
    SameCall<decltype(CudaApi::module_get_function), decltype(&cuModuleGetFunction)>::value);
static_assert(
    SameCall<decltype(CudaApi::func_get_attribute), decltype(&cuFuncGetAttribute)>::value);
static_assert(
    SameCall<decltype(CudaApi::func_set_attribute), decltype(&cuFuncSetAttribute)>::value);
static_assert(SameCall<decltype(CudaApi::launch_kernel), decltype(&cuLaunchKernel)>::value);
static_assert(SameCall<decltype(CudaApi::launch_cooperative_kernel),
                       decltype(&cuLaunchCooperativeKernel)>::value);
static_assert(SameCall<decltype(CudaApi::occupancy_max_active_blocks),
                       decltype(&cuOccupancyMaxActiveBlocksPerMultiprocessor)>::value);
static_assert(
    SameCall<decltype(CudaApi::func_get_param_info), decltype(&cuFuncGetParamInfo)>::value);
static_assert(
    SameCall<decltype(CudaApi::import_external_memory), decltype(&cuImportExternalMemory)>::value);
static_assert(SameCall<decltype(CudaApi::external_memory_get_mapped_buffer),
                       decltype(&cuExternalMemoryGetMappedBuffer)>::value);
static_assert(SameCall<decltype(CudaApi::destroy_external_memory),
                       decltype(&cuDestroyExternalMemory)>::value);
static_assert(SameCall<decltype(CudaApi::import_external_semaphore),
                       decltype(&cuImportExternalSemaphore)>::value);
static_assert(SameCall<decltype(CudaApi::wait_external_semaphores),
                       decltype(&cuWaitExternalSemaphoresAsync)>::value);
static_assert(SameCall<decltype(CudaApi::signal_external_semaphores),
                       decltype(&cuSignalExternalSemaphoresAsync)>::value);
static_assert(SameCall<decltype(CudaApi::destroy_external_semaphore),
                       decltype(&cuDestroyExternalSemaphore)>::value);
static_assert(
    SameCall<decltype(CudaApi::device_can_access_peer), decltype(&cuDeviceCanAccessPeer)>::value);
static_assert(SameCall<decltype(CudaApi::device_get_p2p_attribute),
                       decltype(&cuDeviceGetP2PAttribute)>::value);
static_assert(
    SameCall<decltype(CudaApi::enable_peer_access), decltype(&cuCtxEnablePeerAccess)>::value);
static_assert(
    SameCall<decltype(CudaApi::disable_peer_access), decltype(&cuCtxDisablePeerAccess)>::value);

static_assert(sizeof(CudaKernelNode) == sizeof(CUDA_KERNEL_NODE_PARAMS));
static_assert(offsetof(CudaKernelNode, counts) == offsetof(CUDA_KERNEL_NODE_PARAMS, gridDimX));
static_assert(offsetof(CudaKernelNode, sizes) == offsetof(CUDA_KERNEL_NODE_PARAMS, blockDimX));
static_assert(offsetof(CudaKernelNode, shared_bytes) ==
              offsetof(CUDA_KERNEL_NODE_PARAMS, sharedMemBytes));
static_assert(offsetof(CudaKernelNode, extra) == offsetof(CUDA_KERNEL_NODE_PARAMS, extra));
static_assert(sizeof(CudaCopyNode) == sizeof(CUDA_MEMCPY3D));
static_assert(offsetof(CudaCopyNode, source.type) == offsetof(CUDA_MEMCPY3D, srcMemoryType));
static_assert(offsetof(CudaCopyNode, source.host) == offsetof(CUDA_MEMCPY3D, srcHost));
static_assert(offsetof(CudaCopyNode, source.device) == offsetof(CUDA_MEMCPY3D, srcDevice));
static_assert(offsetof(CudaCopyNode, source.pitch) == offsetof(CUDA_MEMCPY3D, srcPitch));
static_assert(offsetof(CudaCopyNode, destination) == offsetof(CUDA_MEMCPY3D, dstXInBytes));
static_assert(offsetof(CudaCopyNode, destination.type) == offsetof(CUDA_MEMCPY3D, dstMemoryType));
static_assert(offsetof(CudaCopyNode, destination.pitch) == offsetof(CUDA_MEMCPY3D, dstPitch));
static_assert(offsetof(CudaCopyNode, width) == offsetof(CUDA_MEMCPY3D, WidthInBytes));
static_assert(offsetof(CudaCopyNode, depth) == offsetof(CUDA_MEMCPY3D, Depth));
static_assert(sizeof(CudaSetNode) == sizeof(CUDA_MEMSET_NODE_PARAMS));
static_assert(offsetof(CudaSetNode, value) == offsetof(CUDA_MEMSET_NODE_PARAMS, value));
static_assert(offsetof(CudaSetNode, element_size) ==
              offsetof(CUDA_MEMSET_NODE_PARAMS, elementSize));
static_assert(offsetof(CudaSetNode, width) == offsetof(CUDA_MEMSET_NODE_PARAMS, width));
static_assert(offsetof(CudaSetNode, height) == offsetof(CUDA_MEMSET_NODE_PARAMS, height));

static_assert(SameCall<decltype(CudaApi::graph_create), decltype(&cuGraphCreate)>::value);
static_assert(SameCall<decltype(CudaApi::graph_destroy), decltype(&cuGraphDestroy)>::value);
static_assert(
    SameCall<decltype(CudaApi::graph_add_empty_node), decltype(&cuGraphAddEmptyNode)>::value);
static_assert(
    SameCall<decltype(CudaApi::graph_add_kernel_node), decltype(&cuGraphAddKernelNode)>::value);
static_assert(
    SameCall<decltype(CudaApi::graph_add_memcpy_node), decltype(&cuGraphAddMemcpyNode)>::value);
static_assert(
    SameCall<decltype(CudaApi::graph_add_memset_node), decltype(&cuGraphAddMemsetNode)>::value);
static_assert(SameCall<decltype(CudaApi::graph_instantiate), decltype(&cuGraphInstantiate)>::value);
static_assert(SameCall<decltype(CudaApi::graph_exec_kernel_node_set_params),
                       decltype(&cuGraphExecKernelNodeSetParams)>::value);
static_assert(SameCall<decltype(CudaApi::graph_exec_memset_node_set_params),
                       decltype(&cuGraphExecMemsetNodeSetParams)>::value);
static_assert(SameCall<decltype(CudaApi::graph_launch), decltype(&cuGraphLaunch)>::value);
static_assert(
    SameCall<decltype(CudaApi::graph_exec_destroy), decltype(&cuGraphExecDestroy)>::value);
static_assert(SameCall<decltype(CudaApi::graph_exec_memcpy_node_set_params),
                       decltype(&cuGraphExecMemcpyNodeSetParams)>::value);

#endif
