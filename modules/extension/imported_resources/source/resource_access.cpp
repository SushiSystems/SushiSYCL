/**************************************************************************/
/* resource_access.cpp                                                    */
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
 * @file resource_access.cpp
 * @brief Imports memory and semaphores through the backend of a device.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/resource_access.hpp>

#include <algorithm>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_info/device_query.hpp>
#include <SushiSYCL/external_resources/external_memory.hpp>
#include <SushiSYCL/external_resources/external_resource_queries.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        using sycl::ext::oneapi::experimental::external_mem_handle_type;
        using sycl::ext::oneapi::experimental::external_semaphore_handle_type;

        // A program names a kind by the number the runtime gives it.
        static_assert(static_cast<int>(external_mem_handle_type::win32_nt_handle) ==
                          static_cast<int>(Runtime::ExternalMemoryKind::NtHandle) &&
                      static_cast<int>(external_mem_handle_type::win32_nt_dx11_resource) ==
                          static_cast<int>(Runtime::ExternalMemoryKind::D3d11Resource));
        static_assert(static_cast<int>(external_semaphore_handle_type::timeline_win32_nt_handle) ==
                          static_cast<int>(Runtime::ExternalSemaphoreKind::TimelineNtHandle) &&
                      static_cast<int>(external_semaphore_handle_type::win32_nt_dx11_fence) ==
                          static_cast<int>(Runtime::ExternalSemaphoreKind::D3d11Fence));

        /// @brief Returns whether @p device lists @p kind in its answer to @p query.
        bool takes(DeviceHandle device, Runtime::DeviceQuery<std::vector<std::uint64_t>> query,
                   std::uint32_t kind)
        {
            const Result<std::vector<std::uint64_t>> kinds = Runtime::ask(device->device(), query);
            return kinds && std::ranges::find(kinds.value(), kind) != kinds.value().end();
        }

        /// @brief Returns the resource @p request names.
        Runtime::ExternalResource resource_of(const ResourceRequest& request) noexcept
        {
            return {request.handle, request.name, request.file_descriptor};
        }

        /// @brief Calls @p use with the @p Capability of @p device at the library's boundary, or
        /// returns `Status::Unsupported` for a device without it.
        template <typename Capability, typename Use>
        Status with_capability(const char* action, DeviceHandle device, const Use& use) noexcept
        {
            return at_boundary(action,
                               [&]
                               {
                                   const Result<Runtime::Context*> context = device->context();
                                   if (!context)
                                   {
                                       return context.status();
                                   }
                                   auto* const found = context.value()->capability<Capability>();
                                   return found == nullptr ? Status::Unsupported : use(*found);
                               });
        }
    } // namespace

    Status import_memory(DeviceHandle device, const ResourceRequest& request, std::size_t size,
                         std::uintptr_t& memory) noexcept
    {
        return with_capability<Runtime::ExternalMemoryCapability>(
            "the import of memory", device,
            [&](Runtime::ExternalMemoryCapability& imports)
            {
                if (!takes(device, Runtime::K_EXTERNAL_MEMORY_KINDS, request.kind))
                {
                    return Status::Unsupported;
                }
                const Result<Runtime::ImportedMemory> imported =
                    imports.import_memory({static_cast<Runtime::ExternalMemoryKind>(request.kind),
                                           resource_of(request), size});
                memory = imported ? static_cast<std::uintptr_t>(imported.value()) : 0;
                return imported.status();
            });
    }

    Status map_memory(DeviceHandle device, std::uintptr_t memory, std::size_t offset,
                      std::size_t size, void*& address) noexcept
    {
        return with_capability<Runtime::ExternalMemoryCapability>(
            "a mapping of external memory", device,
            [&](Runtime::ExternalMemoryCapability& imports)
            {
                const Result<void*> mapped =
                    imports.map(Runtime::ImportedMemory{memory}, {offset, size});
                address = mapped ? mapped.value() : nullptr;
                return mapped.status();
            });
    }

    Status unmap_memory(DeviceHandle device, void* address) noexcept
    {
        return with_capability<Runtime::ExternalMemoryCapability>(
            "the end of a mapping", device,
            [&](Runtime::ExternalMemoryCapability& imports)
            {
                return imports.unmap(address);
            });
    }

    Status release_memory(DeviceHandle device, std::uintptr_t memory) noexcept
    {
        return with_capability<Runtime::ExternalMemoryCapability>(
            "the release of external memory", device,
            [&](Runtime::ExternalMemoryCapability& imports)
            {
                return imports.release(Runtime::ImportedMemory{memory});
            });
    }

    Status import_semaphore(DeviceHandle device, const ResourceRequest& request,
                            std::uintptr_t& semaphore) noexcept
    {
        return with_capability<Runtime::ExternalSemaphoreCapability>(
            "the import of a semaphore", device,
            [&](Runtime::ExternalSemaphoreCapability& imports)
            {
                if (!takes(device, Runtime::K_EXTERNAL_SEMAPHORE_KINDS, request.kind))
                {
                    return Status::Unsupported;
                }
                const Result<Runtime::ImportedSemaphore> imported = imports.import_semaphore(
                    {static_cast<Runtime::ExternalSemaphoreKind>(request.kind),
                     resource_of(request)});
                semaphore = imported ? static_cast<std::uintptr_t>(imported.value()) : 0;
                return imported.status();
            });
    }

    Status release_semaphore(DeviceHandle device, std::uintptr_t semaphore) noexcept
    {
        return with_capability<Runtime::ExternalSemaphoreCapability>(
            "the release of a semaphore", device,
            [&](Runtime::ExternalSemaphoreCapability& imports)
            {
                return imports.release(Runtime::ImportedSemaphore{semaphore});
            });
    }
} // namespace SushiSYCL::Api
