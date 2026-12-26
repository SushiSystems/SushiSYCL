/**************************************************************************/
/* vulkan_device.cpp                                                      */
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
 * @file vulkan_device.cpp
 * @brief Opens a GPU with Vulkan and chooses its queue and memory.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include "vulkan_device.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "vulkan_platform.hpp"

namespace VulkanInterop
{
    namespace
    {
        /// @brief Returns the first family of @p gpu whose queues draw or compute, or throws.
        std::uint32_t working_family(const VulkanFunctions& functions, Vulkan::PhysicalDevice gpu)
        {
            std::uint32_t count = 0;
            functions.get_queue_families(gpu, &count, nullptr);
            std::vector<Vulkan::QueueFamily> families(count);
            functions.get_queue_families(gpu, &count, families.data());
            const auto found = std::ranges::find_if(
                families,
                [](const Vulkan::QueueFamily& family)
                {
                    return (family.flags &
                            (Vulkan::K_QUEUE_GRAPHICS | Vulkan::K_QUEUE_COMPUTE)) != 0;
                });
            if (found == families.end())
            {
                throw std::runtime_error("the GPU has no queue that draws or computes");
            }
            return static_cast<std::uint32_t>(found - families.begin());
        }
    } // namespace

    VulkanDevice::VulkanDevice(std::shared_ptr<const VulkanInstance> instance,
                               Vulkan::PhysicalDevice gpu)
        : instance_(std::move(instance))
    {
        functions().get_memory_properties(gpu, &memory_);
        family_ = working_family(functions(), gpu);

        const float priority = 1.0F;
        Vulkan::QueueRequest queue;
        queue.family = family_;
        queue.priorities = &priority;
        const Vulkan::TimelineFeature timelines;
        const VulkanPlatform platform = vulkan_platform();
        Vulkan::DeviceRequest request;
        request.next = &timelines;
        request.queue_requests = &queue;
        request.extension_count = static_cast<std::uint32_t>(platform.extensions.size());
        request.extensions = platform.extensions.data();
        call(functions().create_device, gpu, &request, nullptr, &device_);
        functions().get_queue(device_, family_, 0, &queue_);
    }

    VulkanDevice::~VulkanDevice()
    {
        functions().destroy_device(device_, nullptr);
    }

    std::uint32_t VulkanDevice::memory_type(std::uint32_t allowed, std::uint32_t wanted) const
    {
        for (std::uint32_t index = 0; index < memory_.type_count; ++index)
        {
            const bool is_allowed = (allowed & (1U << index)) != 0;
            if (is_allowed && (memory_.types[index].flags & wanted) == wanted)
            {
                return index;
            }
        }
        throw std::runtime_error("the GPU has no memory of the kind a buffer needs");
    }
} // namespace VulkanInterop
