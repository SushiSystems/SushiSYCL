/**************************************************************************/
/* shared_imports_linux.cpp                                               */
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
 * @file shared_imports_linux.cpp
 * @brief Imports objects of Vulkan by their file descriptors.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include "shared_imports.hpp"

#if defined(__linux__)

#include <cstddef>

#include "vulkan_declarations.hpp"
#include "vulkan_handle.hpp"

namespace VulkanInterop
{
    namespace experimental = sycl::ext::oneapi::experimental;

    namespace
    {
        constexpr HandleFunction K_MEMORY{"vkGetMemoryFdKHR",
                                          static_cast<Vulkan::StructureType>(1000074002)};
        constexpr HandleFunction K_SEMAPHORE{"vkGetSemaphoreFdKHR",
                                             static_cast<Vulkan::StructureType>(1000079001)};
    } // namespace

    // The driver owns a descriptor once its import has succeeded, so nothing here closes one.
    experimental::external_mem import_memory(const VulkanDevice& device,
                                             const VulkanBuffer& buffer, const sycl::queue& queue)
    {
        experimental::external_mem_descriptor<experimental::resource_fd> description;
        description.external_resource.file_descriptor =
            handle_of<int>(device, buffer.memory(), K_MEMORY);
        description.handle_type = experimental::external_mem_handle_type::opaque_fd;
        description.size_in_bytes = static_cast<std::size_t>(buffer.allocated_bytes());
        return experimental::import_external_memory(description, queue);
    }

    experimental::external_semaphore import_semaphore(const VulkanDevice& device,
                                                      const VulkanSemaphore& semaphore,
                                                      const sycl::queue& queue)
    {
        using HandleType = experimental::external_semaphore_handle_type;
        experimental::external_semaphore_descriptor<experimental::resource_fd> description;
        description.external_resource.file_descriptor =
            handle_of<int>(device, semaphore.handle(), K_SEMAPHORE);
        description.handle_type = semaphore.type() == SemaphoreType::Timeline
                                      ? HandleType::timeline_fd
                                      : HandleType::opaque_fd;
        return experimental::import_external_semaphore(description, queue);
    }
} // namespace VulkanInterop

#endif
