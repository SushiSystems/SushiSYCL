/**************************************************************************/
/* cuda_library.cpp                                                       */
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
 * @file cuda_library.cpp
 * @brief Loads the CUDA driver and asks it for its functions.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_library.hpp>

#include <cstdint>
#include <utility>

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>
#include <SushiSYCL/dynamic_library/function_finder.hpp>

#include "cuda_library_name.hpp"

namespace SushiSYCL::CudaBackend
{
    namespace
    {
        /// @brief Is `cuGetProcAddress_v2`, which returns a function in the version asked for.
        using ProcAddress = int (*)(const char* symbol, void** function, int version,
                                    std::uint64_t flags, int* found);

        /// @brief Returns what looks functions up through @p proc_address in the interface
        /// @p version.
        FunctionFinder::LookUp functions_of(ProcAddress proc_address, int version)
        {
            return [proc_address, version](const char* name)
            {
                void* address = nullptr;
                int found = 0;
                return proc_address(name, &address, version, 0, &found) == 0 ? address : nullptr;
            };
        }

        /// @brief Fills @p api and returns the name of a missing function, or null.
        const char* fill(CudaApi& api, ProcAddress proc_address)
        {
            FunctionFinder finder(functions_of(proc_address, K_API_VERSION));
            finder.find(api.init, "cuInit")
                .find(api.get_version, "cuDriverGetVersion")
                .find(api.get_error_name, "cuGetErrorName")
                .find(api.get_error_string, "cuGetErrorString")
                .find(api.device_get_count, "cuDeviceGetCount")
                .find(api.device_get, "cuDeviceGet")
                .find(api.device_get_name, "cuDeviceGetName")
                .find(api.device_total_mem, "cuDeviceTotalMem")
                .find(api.device_get_attribute, "cuDeviceGetAttribute")
                .find(api.device_get_uuid, "cuDeviceGetUuid")
                .find(api.device_get_pci_bus_id, "cuDeviceGetPCIBusId")
                .find(api.primary_context_retain, "cuDevicePrimaryCtxRetain")
                .find(api.primary_context_release, "cuDevicePrimaryCtxRelease")
                .find(api.context_get_current, "cuCtxGetCurrent")
                .find(api.context_set_current, "cuCtxSetCurrent")
                .find(api.stream_create, "cuStreamCreate")
                .find(api.stream_destroy, "cuStreamDestroy")
                .find(api.stream_synchronize, "cuStreamSynchronize")
                .find(api.stream_wait_event, "cuStreamWaitEvent")
                .find(api.event_create, "cuEventCreate")
                .find(api.event_destroy, "cuEventDestroy")
                .find(api.event_record, "cuEventRecord")
                .find(api.event_query, "cuEventQuery")
                .find(api.event_synchronize, "cuEventSynchronize")
                .find(api.event_elapsed_time, "cuEventElapsedTime");
            finder.find(api.mem_get_info, "cuMemGetInfo")
                .find(api.mem_alloc, "cuMemAlloc")
                .find(api.mem_alloc_managed, "cuMemAllocManaged")
                .find(api.mem_free, "cuMemFree")
                .find(api.mem_host_alloc, "cuMemHostAlloc")
                .find(api.mem_free_host, "cuMemFreeHost")
                .find(api.mem_alloc_async, "cuMemAllocAsync")
                .find(api.mem_free_async, "cuMemFreeAsync")
                .find(api.pointer_get_attribute, "cuPointerGetAttribute")
                .find(api.memcpy_async, "cuMemcpyAsync")
                .find(api.memcpy_2d_async, "cuMemcpy2DAsync")
                .find(api.memset_d8_async, "cuMemsetD8Async")
                .find(api.memset_d16_async, "cuMemsetD16Async")
                .find(api.memset_d32_async, "cuMemsetD32Async")
                .find(api.module_load_data_ex, "cuModuleLoadDataEx")
                .find(api.module_unload, "cuModuleUnload")
                .find(api.module_get_function, "cuModuleGetFunction")
                .find(api.func_get_attribute, "cuFuncGetAttribute")
                .find(api.func_set_attribute, "cuFuncSetAttribute")
                .find(api.launch_kernel, "cuLaunchKernel")
                .find(api.launch_cooperative_kernel, "cuLaunchCooperativeKernel")
                .find(api.occupancy_max_active_blocks,
                      "cuOccupancyMaxActiveBlocksPerMultiprocessor");
            finder.find(api.import_external_memory, "cuImportExternalMemory")
                .find(api.external_memory_get_mapped_buffer, "cuExternalMemoryGetMappedBuffer")
                .find(api.destroy_external_memory, "cuDestroyExternalMemory")
                .find(api.import_external_semaphore, "cuImportExternalSemaphore")
                .find(api.wait_external_semaphores, "cuWaitExternalSemaphoresAsync")
                .find(api.signal_external_semaphores, "cuSignalExternalSemaphoresAsync")
                .find(api.destroy_external_semaphore, "cuDestroyExternalSemaphore")
                .find(api.device_can_access_peer, "cuDeviceCanAccessPeer")
                .find(api.device_get_p2p_attribute, "cuDeviceGetP2PAttribute")
                .find(api.enable_peer_access, "cuCtxEnablePeerAccess")
                .find(api.disable_peer_access, "cuCtxDisablePeerAccess");
            finder.find(api.graph_create, "cuGraphCreate")
                .find(api.graph_destroy, "cuGraphDestroy")
                .find(api.graph_add_empty_node, "cuGraphAddEmptyNode")
                .find(api.graph_add_kernel_node, "cuGraphAddKernelNode")
                .find(api.graph_add_memcpy_node, "cuGraphAddMemcpyNode")
                .find(api.graph_add_memset_node, "cuGraphAddMemsetNode")
                .find(api.graph_instantiate, "cuGraphInstantiateWithFlags")
                .find(api.graph_exec_kernel_node_set_params, "cuGraphExecKernelNodeSetParams")
                .find(api.graph_exec_memcpy_node_set_params, "cuGraphExecMemcpyNodeSetParams")
                .find(api.graph_exec_memset_node_set_params, "cuGraphExecMemsetNodeSetParams")
                .find(api.graph_launch, "cuGraphLaunch")
                .find(api.graph_exec_destroy, "cuGraphExecDestroy");
            FunctionFinder(functions_of(proc_address, K_PARAM_INFO_VERSION))
                .find_optional(api.func_get_param_info, "cuFuncGetParamInfo");
            return finder.missing();
        }
    } // namespace

    LoadedCudaApi load_cuda_api()
    {
        OpenedLibrary opened = DynamicLibrary::open(K_CUDA_LIBRARY_NAME);
        if (!opened.library)
        {
            return {nullptr, std::move(opened.problem)};
        }
        const auto proc_address =
            reinterpret_cast<ProcAddress>(opened.library->symbol("cuGetProcAddress_v2"));
        if (proc_address == nullptr)
        {
            return {nullptr, "the driver is older than CUDA 12.0"};
        }
        return load_functions<CudaApi>(std::move(*opened.library), "the driver",
                                       [proc_address](CudaApi& api, const DynamicLibrary&)
                                       {
                                           return fill(api, proc_address);
                                       });
    }
} // namespace SushiSYCL::CudaBackend
