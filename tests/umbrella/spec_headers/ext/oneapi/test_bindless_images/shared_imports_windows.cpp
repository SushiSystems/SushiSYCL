/**************************************************************************/
/* shared_imports_windows.cpp                                             */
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
 * @file shared_imports_windows.cpp
 * @brief Imports objects of Vulkan by their NT handles.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include "shared_imports.hpp"

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstddef>

#include "vulkan_declarations.hpp"
#include "vulkan_handle.hpp"

namespace VulkanInterop
{
    namespace experimental = sycl::ext::oneapi::experimental;

    namespace
    {
        constexpr HandleFunction K_MEMORY{"vkGetMemoryWin32HandleKHR",
                                          static_cast<Vulkan::StructureType>(1000073003)};
        constexpr HandleFunction K_SEMAPHORE{"vkGetSemaphoreWin32HandleKHR",
                                             static_cast<Vulkan::StructureType>(1000078003)};
    } // namespace

    experimental::external_mem import_memory(const VulkanDevice& device,
                                             const VulkanBuffer& buffer, const sycl::queue& queue)
    {
        experimental::external_mem_descriptor<experimental::resource_win32_handle> description;
        description.external_resource.handle =
            handle_of<HANDLE>(device, buffer.memory(), K_MEMORY);
        description.handle_type = experimental::external_mem_handle_type::win32_nt_handle;
        description.size_in_bytes = static_cast<std::size_t>(buffer.allocated_bytes());
        const experimental::external_mem memory =
            experimental::import_external_memory(description, queue);
        // The import keeps the memory; the handle is still the program's.
        CloseHandle(description.external_resource.handle);
        return memory;
    }

    experimental::external_semaphore import_semaphore(const VulkanDevice& device,
                                                      const VulkanSemaphore& semaphore,
                                                      const sycl::queue& queue)
    {
        using HandleType = experimental::external_semaphore_handle_type;
        experimental::external_semaphore_descriptor<experimental::resource_win32_handle>
            description;
        description.external_resource.handle =
            handle_of<HANDLE>(device, semaphore.handle(), K_SEMAPHORE);
        description.handle_type = semaphore.type() == SemaphoreType::Timeline
                                      ? HandleType::timeline_win32_nt_handle
                                      : HandleType::win32_nt_handle;
        const experimental::external_semaphore imported =
            experimental::import_external_semaphore(description, queue);
        CloseHandle(description.external_resource.handle);
        return imported;
    }
} // namespace VulkanInterop

#endif
