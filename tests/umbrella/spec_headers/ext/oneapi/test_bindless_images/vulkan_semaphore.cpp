/**************************************************************************/
/* vulkan_semaphore.cpp                                                   */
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
 * @file vulkan_semaphore.cpp
 * @brief Makes a semaphore of Vulkan and lets the host wait for it.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include "vulkan_semaphore.hpp"

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>

#include "vulkan_platform.hpp"

namespace VulkanInterop
{
    VulkanSemaphore::VulkanSemaphore(const VulkanDevice& device, SemaphoreType type)
        : device_(device), type_(type)
    {
        Vulkan::SharedSemaphore shared;
        shared.handle_kinds = vulkan_platform().handle_kind;
        Vulkan::SemaphoreKind kind;
        kind.next = &shared;
        kind.counts = type == SemaphoreType::Timeline ? 1 : 0;
        Vulkan::SemaphoreRequest request;
        request.next = &kind;
        call(device.functions().create_semaphore, device.handle(), &request, nullptr, &semaphore_);
    }

    VulkanSemaphore::~VulkanSemaphore()
    {
        device_.functions().destroy_semaphore(device_.handle(), semaphore_, nullptr);
    }

    bool VulkanSemaphore::reaches(std::uint64_t value, std::chrono::nanoseconds limit) const
    {
        Vulkan::SemaphoreWait wait;
        wait.semaphores = &semaphore_;
        wait.values = &value;
        const auto nanoseconds = static_cast<std::uint64_t>(limit.count());
        const Vulkan::Result result =
            device_.functions().wait_semaphores(device_.handle(), &wait, nanoseconds);
        if (result != Vulkan::Result::Success && result != Vulkan::Result::Timeout)
        {
            throw std::runtime_error("vkWaitSemaphores answered " +
                                     std::to_string(static_cast<int>(result)));
        }
        return result == Vulkan::Result::Success;
    }
} // namespace VulkanInterop
