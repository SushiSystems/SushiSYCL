/**************************************************************************/
/* hip_library.cpp                                                        */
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
 * @file hip_library.cpp
 * @brief Loads the HIP runtime and finds its functions.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_library.hpp>

#include <utility>

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

#include "hip_library_names.hpp"

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Keeps HIP loaded beside its functions.
        struct LibraryWithApi
        {
                DynamicLibrary library; /**< Is HIP. */
                HipApi api;             /**< Holds its functions. */
        };

        /// @brief Fills a table with functions a library exports.
        class SymbolFinder final
        {
            public:
                /// @brief Looks in @p library.
                explicit SymbolFinder(const DynamicLibrary& library) noexcept : library_(library)
                {
                }

                /// @brief Sets @p function to the exported function @p name, which must exist.
                template <typename Function>
                SymbolFinder& find(Function& function, const char* name)
                {
                    function = reinterpret_cast<Function>(library_.symbol(name));
                    if (function == nullptr && missing_ == nullptr)
                    {
                        missing_ = name;
                    }
                    return *this;
                }

                /// @brief Returns the first function that is missing, or null.
                [[nodiscard]] const char* missing() const noexcept
                {
                    return missing_;
                }

            private:
                const DynamicLibrary& library_;
                const char* missing_ = nullptr;
        };

        /// @brief Fills @p api from @p library and returns the name of a missing function, or null.
        const char* fill(HipApi& api, const DynamicLibrary& library)
        {
            SymbolFinder finder(library);
            finder.find(api.init, "hipInit")
                .find(api.runtime_get_version, "hipRuntimeGetVersion")
                .find(api.get_error_name, "hipDrvGetErrorName")
                .find(api.get_error_string, "hipDrvGetErrorString")
                .find(api.get_device_count, "hipGetDeviceCount")
                .find(api.device_get_name, "hipDeviceGetName")
                .find(api.device_total_mem, "hipDeviceTotalMem")
                .find(api.device_get_attribute, "hipDeviceGetAttribute")
                .find(api.device_get_uuid, "hipDeviceGetUuid")
                .find(api.device_get_pci_bus_id, "hipDeviceGetPCIBusId")
                .find(api.get_device_properties, "hipGetDevicePropertiesR0600")
                .find(api.get_device, "hipGetDevice")
                .find(api.set_device, "hipSetDevice")
                .find(api.stream_create, "hipStreamCreateWithFlags")
                .find(api.stream_destroy, "hipStreamDestroy")
                .find(api.stream_synchronize, "hipStreamSynchronize")
                .find(api.stream_wait_event, "hipStreamWaitEvent")
                .find(api.event_create, "hipEventCreateWithFlags")
                .find(api.event_destroy, "hipEventDestroy")
                .find(api.event_record, "hipEventRecord")
                .find(api.event_query, "hipEventQuery")
                .find(api.event_synchronize, "hipEventSynchronize")
                .find(api.event_elapsed_time, "hipEventElapsedTime");
            finder.find(api.mem_get_info, "hipMemGetInfo")
                .find(api.malloc_device, "hipMalloc")
                .find(api.malloc_managed, "hipMallocManaged")
                .find(api.free_device, "hipFree")
                .find(api.host_malloc, "hipHostMalloc")
                .find(api.host_free, "hipHostFree")
                .find(api.malloc_async, "hipMallocAsync")
                .find(api.free_async, "hipFreeAsync")
                .find(api.memcpy_async, "hipMemcpyAsync")
                .find(api.memcpy_2d_async, "hipMemcpy2DAsync")
                .find(api.memset_d8_async, "hipMemsetD8Async")
                .find(api.memset_d16_async, "hipMemsetD16Async")
                .find(api.memset_d32_async, "hipMemsetD32Async")
                .find(api.module_load_data, "hipModuleLoadData")
                .find(api.module_unload, "hipModuleUnload")
                .find(api.module_get_function, "hipModuleGetFunction")
                .find(api.func_get_attribute, "hipFuncGetAttribute")
                .find(api.launch_kernel, "hipModuleLaunchKernel")
                .find(api.launch_cooperative_kernel, "hipModuleLaunchCooperativeKernel")
                .find(api.occupancy_max_active_blocks,
                      "hipModuleOccupancyMaxActiveBlocksPerMultiprocessor");
            finder.find(api.import_external_memory, "hipImportExternalMemory")
                .find(api.external_memory_get_mapped_buffer, "hipExternalMemoryGetMappedBuffer")
                .find(api.destroy_external_memory, "hipDestroyExternalMemory")
                .find(api.import_external_semaphore, "hipImportExternalSemaphore")
                .find(api.wait_external_semaphores, "hipWaitExternalSemaphoresAsync")
                .find(api.signal_external_semaphores, "hipSignalExternalSemaphoresAsync")
                .find(api.destroy_external_semaphore, "hipDestroyExternalSemaphore")
                .find(api.device_can_access_peer, "hipDeviceCanAccessPeer")
                .find(api.device_get_p2p_attribute, "hipDeviceGetP2PAttribute")
                .find(api.enable_peer_access, "hipDeviceEnablePeerAccess")
                .find(api.disable_peer_access, "hipDeviceDisablePeerAccess");
            finder.find(api.graph_create, "hipGraphCreate")
                .find(api.graph_destroy, "hipGraphDestroy")
                .find(api.graph_add_empty_node, "hipGraphAddEmptyNode")
                .find(api.graph_add_kernel_node, "hipGraphAddKernelNode")
                .find(api.graph_add_memcpy_node_1d, "hipGraphAddMemcpyNode1D")
                .find(api.graph_add_memcpy_node, "hipGraphAddMemcpyNode")
                .find(api.graph_add_memset_node, "hipGraphAddMemsetNode")
                .find(api.graph_instantiate, "hipGraphInstantiate")
                .find(api.graph_exec_kernel_node_set_params, "hipGraphExecKernelNodeSetParams")
                .find(api.graph_exec_memcpy_node_set_params_1d, "hipGraphExecMemcpyNodeSetParams1D")
                .find(api.graph_exec_memset_node_set_params, "hipGraphExecMemsetNodeSetParams")
                .find(api.graph_launch, "hipGraphLaunch")
                .find(api.graph_exec_destroy, "hipGraphExecDestroy");
            return finder.missing();
        }
    } // namespace

    LoadedHipApi load_hip_api()
    {
        std::string problem;
        for (const char* const name : K_HIP_LIBRARY_NAMES)
        {
            OpenedLibrary opened = DynamicLibrary::open(name);
            if (!opened.library)
            {
                problem += (problem.empty() ? "" : "; ") + opened.problem;
                continue;
            }
            const auto loaded =
                std::make_shared<LibraryWithApi>(LibraryWithApi{std::move(*opened.library), {}});
            if (const char* const missing = fill(loaded->api, loaded->library); missing != nullptr)
            {
                return {nullptr, std::string(name) + " has no function " + missing};
            }
            return {std::shared_ptr<const HipApi>(loaded, &loaded->api), {}};
        }
        return {nullptr, std::move(problem)};
    }
} // namespace SushiSYCL::HipBackend
