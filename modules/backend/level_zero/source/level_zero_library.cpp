/**************************************************************************/
/* level_zero_library.cpp                                                 */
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
 * @file level_zero_library.cpp
 * @brief Loads the Level Zero loader and finds its functions.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_library.hpp>

#include <utility>

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

#include "level_zero_library_name.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    namespace
    {
        /// @brief Keeps the loader loaded beside its functions.
        struct LibraryWithApi
        {
                DynamicLibrary library; /**< Is the loader. */
                LevelZeroApi api;       /**< Holds its functions. */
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

                /// @brief Sets @p function to the exported function @p name, or to null without one.
                template <typename Function>
                SymbolFinder& find_optional(Function& function, const char* name)
                {
                    function = reinterpret_cast<Function>(library_.symbol(name));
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
        const char* fill(LevelZeroApi& api, const DynamicLibrary& library)
        {
            SymbolFinder finder(library);
            finder.find(api.init, "zeInit")
                .find(api.driver_get, "zeDriverGet")
                .find(api.driver_get_api_version, "zeDriverGetApiVersion")
                .find(api.driver_get_properties, "zeDriverGetProperties")
                .find(api.driver_get_extensions, "zeDriverGetExtensionProperties")
                .find(api.device_get, "zeDeviceGet")
                .find(api.device_get_properties, "zeDeviceGetProperties")
                .find(api.device_get_pci_properties, "zeDevicePciGetPropertiesExt")
                .find(api.device_get_compute_properties, "zeDeviceGetComputeProperties")
                .find(api.device_get_module_properties, "zeDeviceGetModuleProperties")
                .find(api.device_get_memory_properties, "zeDeviceGetMemoryProperties")
                .find(api.device_get_memory_access, "zeDeviceGetMemoryAccessProperties")
                .find(api.device_get_cache_properties, "zeDeviceGetCacheProperties")
                .find(api.device_get_queue_groups, "zeDeviceGetCommandQueueGroupProperties")
                .find(api.device_get_external_memory, "zeDeviceGetExternalMemoryProperties")
                .find(api.context_create, "zeContextCreate")
                .find(api.context_destroy, "zeContextDestroy")
                .find(api.list_create_immediate, "zeCommandListCreateImmediate")
                .find(api.list_create, "zeCommandListCreate")
                .find(api.list_close, "zeCommandListClose")
                .find(api.list_destroy, "zeCommandListDestroy")
                .find(api.list_synchronize, "zeCommandListHostSynchronize")
                .find(api.list_wait_on_events, "zeCommandListAppendWaitOnEvents")
                .find(api.list_signal_event, "zeCommandListAppendSignalEvent")
                .find(api.list_write_timestamp, "zeCommandListAppendWriteGlobalTimestamp")
                .find(api.list_copy, "zeCommandListAppendMemoryCopy")
                .find(api.list_copy_region, "zeCommandListAppendMemoryCopyRegion")
                .find(api.list_fill, "zeCommandListAppendMemoryFill")
                .find(api.list_launch, "zeCommandListAppendLaunchKernel")
                .find(api.list_launch_cooperative, "zeCommandListAppendLaunchCooperativeKernel");
            finder.find(api.event_pool_create, "zeEventPoolCreate")
                .find(api.event_pool_destroy, "zeEventPoolDestroy")
                .find(api.event_create, "zeEventCreate")
                .find(api.event_destroy, "zeEventDestroy")
                .find(api.event_synchronize, "zeEventHostSynchronize")
                .find(api.event_query, "zeEventQueryStatus")
                .find(api.event_reset, "zeEventHostReset")
                .find(api.mem_alloc_device, "zeMemAllocDevice")
                .find(api.mem_alloc_shared, "zeMemAllocShared")
                .find(api.mem_alloc_host, "zeMemAllocHost")
                .find(api.mem_free, "zeMemFree")
                .find(api.module_create, "zeModuleCreate")
                .find(api.module_destroy, "zeModuleDestroy")
                .find(api.log_get_string, "zeModuleBuildLogGetString")
                .find(api.log_destroy, "zeModuleBuildLogDestroy")
                .find(api.kernel_create, "zeKernelCreate")
                .find(api.kernel_destroy, "zeKernelDestroy")
                .find(api.kernel_get_properties, "zeKernelGetProperties")
                .find(api.kernel_suggest_cooperative_groups,
                      "zeKernelSuggestMaxCooperativeGroupCount")
                .find(api.kernel_set_group_size, "zeKernelSetGroupSize")
                .find(api.kernel_set_argument, "zeKernelSetArgumentValue")
                .find(api.kernel_set_indirect_access, "zeKernelSetIndirectAccess");
            finder
                .find_optional(api.list_append_lists, "zeCommandListImmediateAppendCommandListsExp")
                .find_optional(api.device_import_semaphore, "zeDeviceImportExternalSemaphoreExt")
                .find_optional(api.device_release_semaphore, "zeDeviceReleaseExternalSemaphoreExt")
                .find_optional(api.list_signal_semaphore,
                               "zeCommandListAppendSignalExternalSemaphoreExt")
                .find_optional(api.list_wait_semaphore,
                               "zeCommandListAppendWaitExternalSemaphoreExt");
            return finder.missing();
        }
    } // namespace

    LoadedLevelZeroApi load_level_zero_api()
    {
        OpenedLibrary opened = DynamicLibrary::open(K_LEVEL_ZERO_LIBRARY_NAME);
        if (!opened.library)
        {
            return {nullptr, std::move(opened.problem)};
        }
        const auto loaded =
            std::make_shared<LibraryWithApi>(LibraryWithApi{std::move(*opened.library), {}});
        if (const char* const missing = fill(loaded->api, loaded->library); missing != nullptr)
        {
            return {nullptr, std::string("the Level Zero loader has no function ") + missing};
        }
        return {std::shared_ptr<const LevelZeroApi>(loaded, &loaded->api), {}};
    }
} // namespace SushiSYCL::LevelZeroBackend
