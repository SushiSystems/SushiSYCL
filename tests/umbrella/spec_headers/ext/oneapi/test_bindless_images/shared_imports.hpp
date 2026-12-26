/**************************************************************************/
/* shared_imports.hpp                                                     */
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
 * @file shared_imports.hpp
 * @brief Declares how a queue takes memory and semaphores of Vulkan.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <sycl/ext/oneapi/bindless_images.hpp>

#include "vulkan_buffer.hpp"
#include "vulkan_device.hpp"
#include "vulkan_semaphore.hpp"

namespace VulkanInterop
{
    /// @brief Imports the memory of @p buffer, which @p device made, for the device of @p queue.
    [[nodiscard]] sycl::ext::oneapi::experimental::external_mem
    import_memory(const VulkanDevice& device, const VulkanBuffer& buffer, const sycl::queue& queue);

    /// @brief Imports @p semaphore, which @p device made, for the device of @p queue.
    [[nodiscard]] sycl::ext::oneapi::experimental::external_semaphore
    import_semaphore(const VulkanDevice& device, const VulkanSemaphore& semaphore,
                     const sycl::queue& queue);
} // namespace VulkanInterop
