/**************************************************************************/
/* vulkan_semaphore.hpp                                                   */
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
 * @file vulkan_semaphore.hpp
 * @brief Declares a semaphore of Vulkan another interface can use.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <chrono>
#include <cstdint>

#include "vulkan_declarations.hpp"
#include "vulkan_device.hpp"

namespace VulkanInterop
{
    /// @brief Says how a semaphore tells that it was signalled.
    enum class SemaphoreType : std::uint8_t
    {
        Binary,   /**< Is signalled or not. */
        Timeline, /**< Counts up. */
    };

    /// @brief Holds a semaphore with a handle for another interface.
    class VulkanSemaphore final
    {
        public:
            /// @brief Makes a semaphore on @p device, which outlives it; one that counts is at 0.
            VulkanSemaphore(const VulkanDevice& device, SemaphoreType type);
            VulkanSemaphore(const VulkanSemaphore&) = delete;
            VulkanSemaphore& operator=(const VulkanSemaphore&) = delete;
            VulkanSemaphore(VulkanSemaphore&&) = delete;
            VulkanSemaphore& operator=(VulkanSemaphore&&) = delete;
            ~VulkanSemaphore();

            /// @brief Returns Vulkan's name of the semaphore.
            [[nodiscard]] Vulkan::Semaphore handle() const noexcept
            {
                return semaphore_;
            }

            /// @brief Returns how it counts.
            [[nodiscard]] SemaphoreType type() const noexcept
            {
                return type_;
            }

            /// @brief Lets the host wait at most @p limit and returns whether @p value was reached,
            /// or throws.
            /// @pre The semaphore counts.
            [[nodiscard]] bool reaches(std::uint64_t value, std::chrono::nanoseconds limit) const;

        private:
            const VulkanDevice& device_;
            SemaphoreType type_;
            Vulkan::Semaphore semaphore_{};
    };
} // namespace VulkanInterop
