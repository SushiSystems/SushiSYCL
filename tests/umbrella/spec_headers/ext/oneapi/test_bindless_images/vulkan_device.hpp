/**************************************************************************/
/* vulkan_device.hpp                                                      */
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
 * @file vulkan_device.hpp
 * @brief Declares the GPU Vulkan has opened for sharing.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <cstdint>
#include <memory>

#include "vulkan_declarations.hpp"
#include "vulkan_functions.hpp"
#include "vulkan_instance.hpp"

namespace VulkanInterop
{
    /// @brief Opens one queue on a GPU, with semaphores that count and the export of handles.
    class VulkanDevice final
    {
        public:
            /// @brief Opens @p gpu, which @p instance found, or throws.
            VulkanDevice(std::shared_ptr<const VulkanInstance> instance,
                         Vulkan::PhysicalDevice gpu);
            VulkanDevice(const VulkanDevice&) = delete;
            VulkanDevice& operator=(const VulkanDevice&) = delete;
            VulkanDevice(VulkanDevice&&) = delete;
            VulkanDevice& operator=(VulkanDevice&&) = delete;
            ~VulkanDevice();

            /// @brief Returns the instance, whose functions take this device.
            [[nodiscard]] const VulkanInstance& instance() const noexcept
            {
                return *instance_;
            }

            /// @brief Returns Vulkan's functions.
            [[nodiscard]] const VulkanFunctions& functions() const noexcept
            {
                return instance_->functions();
            }

            /// @brief Returns Vulkan's name of the device.
            [[nodiscard]] Vulkan::Device handle() const noexcept
            {
                return device_;
            }

            /// @brief Returns the one queue.
            [[nodiscard]] Vulkan::Queue queue() const noexcept
            {
                return queue_;
            }

            /// @brief Returns the family of the queue.
            [[nodiscard]] std::uint32_t family() const noexcept
            {
                return family_;
            }

            /// @brief Returns the first of the types in the bits of @p allowed that can do all of
            /// @p wanted, or throws.
            [[nodiscard]] std::uint32_t memory_type(std::uint32_t allowed,
                                                    std::uint32_t wanted) const;

        private:
            std::shared_ptr<const VulkanInstance> instance_;
            Vulkan::MemoryProperties memory_;
            std::uint32_t family_ = 0;
            Vulkan::Device device_ = nullptr;
            Vulkan::Queue queue_ = nullptr;
    };
} // namespace VulkanInterop
