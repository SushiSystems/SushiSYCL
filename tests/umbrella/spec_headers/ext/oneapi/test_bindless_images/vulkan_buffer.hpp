/**************************************************************************/
/* vulkan_buffer.hpp                                                      */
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
 * @file vulkan_buffer.hpp
 * @brief Declares a buffer of Vulkan with its own memory.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <cstdint>
#include <vector>

#include "vulkan_declarations.hpp"
#include "vulkan_device.hpp"

namespace VulkanInterop
{
    /// @brief Says where the memory of a buffer lies and who else can use it.
    enum class BufferMemory : std::uint8_t
    {
        Shared,          /**< Lies on the GPU and has a handle for another interface. */
        SharedDedicated, /**< Is shared and serves this one buffer, as a driver may ask. */
        ReadByHost,      /**< Has an address on the host. */
    };

    /// @brief Holds a buffer of 32-bit words.
    class VulkanBuffer final
    {
        public:
            /// @brief Makes a buffer of @p words words on @p device, which outlives it.
            VulkanBuffer(const VulkanDevice& device, BufferMemory kind, std::uint64_t words);
            VulkanBuffer(const VulkanBuffer&) = delete;
            VulkanBuffer& operator=(const VulkanBuffer&) = delete;
            VulkanBuffer(VulkanBuffer&&) = delete;
            VulkanBuffer& operator=(VulkanBuffer&&) = delete;
            ~VulkanBuffer();

            /// @brief Returns Vulkan's name of the buffer.
            [[nodiscard]] Vulkan::Buffer handle() const noexcept
            {
                return buffer_;
            }

            /// @brief Returns Vulkan's name of its memory.
            [[nodiscard]] Vulkan::DeviceMemory memory() const noexcept
            {
                return memory_;
            }

            /// @brief Returns the bytes of the memory, which can be more than the buffer has.
            [[nodiscard]] std::uint64_t allocated_bytes() const noexcept
            {
                return allocated_bytes_;
            }

            /// @brief Returns the bytes of the buffer.
            [[nodiscard]] std::uint64_t bytes() const noexcept
            {
                return words_ * sizeof(std::uint32_t);
            }

            /// @brief Returns a copy of the words.
            /// @pre The buffer is `ReadByHost`, and no work on it is left.
            [[nodiscard]] std::vector<std::uint32_t> read() const;

        private:
            const VulkanDevice& device_;
            std::uint64_t words_;
            std::uint64_t allocated_bytes_ = 0;
            Vulkan::Buffer buffer_{};
            Vulkan::DeviceMemory memory_{};
    };
} // namespace VulkanInterop
