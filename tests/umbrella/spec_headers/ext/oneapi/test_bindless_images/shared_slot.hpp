/**************************************************************************/
/* shared_slot.hpp                                                        */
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
 * @file shared_slot.hpp
 * @brief Declares a buffer both interfaces use and its mapping for a queue.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <cstdint>

#include <sycl/ext/oneapi/bindless_images.hpp>

#include "shared_imports.hpp"
#include "vulkan_buffer.hpp"
#include "vulkan_device.hpp"

namespace VulkanInterop
{
    /// @brief Holds a buffer of Vulkan and the address a queue has for a part of it.
    class SharedSlot final
    {
        public:
            /// @brief Makes a buffer of @p words words and maps @p part_words of them behind the
            /// first @p offset_words for @p queue.
            SharedSlot(const VulkanDevice& device, const sycl::queue& queue, BufferMemory kind,
                       std::uint64_t words, std::uint64_t offset_words, std::uint64_t part_words)
                : queue_(queue), buffer_(device, kind, words),
                  memory_(import_memory(device, buffer_, queue)),
                  words_(static_cast<std::uint32_t*>(
                      sycl::ext::oneapi::experimental::map_external_linear_memory(
                          memory_, offset_words * sizeof(std::uint32_t),
                          part_words * sizeof(std::uint32_t), queue)))
            {
            }

            /// @brief Makes a buffer of @p words words and maps all of it for @p queue.
            SharedSlot(const VulkanDevice& device, const sycl::queue& queue, BufferMemory kind,
                       std::uint64_t words)
                : SharedSlot(device, queue, kind, words, 0, words)
            {
            }

            SharedSlot(const SharedSlot&) = delete;
            SharedSlot& operator=(const SharedSlot&) = delete;
            SharedSlot(SharedSlot&&) = delete;
            SharedSlot& operator=(SharedSlot&&) = delete;

            /// @brief Waits for the queue and ends the mapping.
            ~SharedSlot()
            {
                queue_.wait();
                sycl::ext::oneapi::experimental::unmap_external_linear_memory(words_, queue_);
                sycl::ext::oneapi::experimental::release_external_memory(memory_, queue_);
            }

            /// @brief Returns the buffer as Vulkan knows it.
            [[nodiscard]] const VulkanBuffer& buffer() const noexcept
            {
                return buffer_;
            }

            /// @brief Returns the address of the mapped words on the device of the queue.
            [[nodiscard]] std::uint32_t* words() const noexcept
            {
                return words_;
            }

        private:
            sycl::queue queue_;
            VulkanBuffer buffer_;
            sycl::ext::oneapi::experimental::external_mem memory_;
            std::uint32_t* words_;
    };
} // namespace VulkanInterop
