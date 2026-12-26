/**************************************************************************/
/* vulkan_commands.hpp                                                    */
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
 * @file vulkan_commands.hpp
 * @brief Declares the work Vulkan does on a shared buffer.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <cstdint>

#include "vulkan_buffer.hpp"
#include "vulkan_declarations.hpp"
#include "vulkan_device.hpp"
#include "vulkan_semaphore.hpp"

namespace VulkanInterop
{
    /// @brief Names a semaphore and the value waited for or signalled.
    struct SemaphorePoint
    {
            const VulkanSemaphore& semaphore; /**< Is the semaphore. */
            std::uint64_t value;              /**< Is not read for a binary one. */
    };

    /**
     * @brief Records commands and gives them to the queue, one submission after another.
     *
     * Each command sees what those before it wrote. `submit` or `submit_between` ends the recording
     * and the next command begins another.
     */
    class VulkanCommands final
    {
        public:
            /// @brief Works on @p device, which outlives it.
            explicit VulkanCommands(const VulkanDevice& device);
            VulkanCommands(const VulkanCommands&) = delete;
            VulkanCommands& operator=(const VulkanCommands&) = delete;
            VulkanCommands(VulkanCommands&&) = delete;
            VulkanCommands& operator=(VulkanCommands&&) = delete;

            /// @brief Waits for the work that is left.
            ~VulkanCommands();

            /// @brief Takes @p buffer over from the interface that shares it.
            VulkanCommands& acquire(const VulkanBuffer& buffer);

            /// @brief Gives @p buffer to the interface that shares it.
            VulkanCommands& release(const VulkanBuffer& buffer);

            /// @brief Writes @p word to all of @p buffer.
            VulkanCommands& fill(const VulkanBuffer& buffer, std::uint32_t word);

            /// @brief Copies all of @p from to @p to, behind its first @p offset bytes.
            VulkanCommands& copy(const VulkanBuffer& from, const VulkanBuffer& to,
                                 std::uint64_t offset = 0);

            /// @brief Starts the commands.
            void submit();

            /// @brief Starts the commands once @p before is signalled and signals @p after then.
            void submit_between(const SemaphorePoint& before, const SemaphorePoint& after);

            /// @brief Lets the host wait for everything that was submitted.
            void finish() const;

        private:
            /// @brief Returns the open command buffer, which it begins when there is none.
            Vulkan::CommandBuffer recording();

            /// @brief Orders the commands before against those after it.
            void order(std::uint32_t after_stage, std::uint32_t after_access);

            /// @brief Moves @p buffer between two families.
            void hand_over(const VulkanBuffer& buffer, std::uint32_t from, std::uint32_t to);

            /// @brief Ends the recording and gives it to the queue with @p submission's semaphores.
            void start(Vulkan::Submission submission);

            const VulkanDevice& device_;
            Vulkan::CommandPool pool_{};
            Vulkan::CommandBuffer open_ = nullptr;
    };
} // namespace VulkanInterop
