/**************************************************************************/
/* shared_signal.hpp                                                      */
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
 * @file shared_signal.hpp
 * @brief Declares a semaphore both interfaces use.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <sycl/ext/oneapi/bindless_images.hpp>

#include "shared_imports.hpp"
#include "vulkan_device.hpp"
#include "vulkan_semaphore.hpp"

namespace VulkanInterop
{
    /// @brief Holds a semaphore of Vulkan and its import for a queue.
    class SharedSignal final
    {
        public:
            /// @brief Makes a semaphore of @p type on @p device and imports it for @p queue.
            SharedSignal(const VulkanDevice& device, const sycl::queue& queue, SemaphoreType type)
                : queue_(queue), semaphore_(device, type),
                  imported_(import_semaphore(device, semaphore_, queue))
            {
            }

            SharedSignal(const SharedSignal&) = delete;
            SharedSignal& operator=(const SharedSignal&) = delete;
            SharedSignal(SharedSignal&&) = delete;
            SharedSignal& operator=(SharedSignal&&) = delete;

            /// @brief Waits for the queue and gives the semaphore back.
            ~SharedSignal()
            {
                queue_.wait();
                sycl::ext::oneapi::experimental::release_external_semaphore(imported_, queue_);
            }

            /// @brief Returns the semaphore as Vulkan knows it.
            [[nodiscard]] const VulkanSemaphore& vulkan() const noexcept
            {
                return semaphore_;
            }

            /// @brief Returns the semaphore as the queue knows it.
            [[nodiscard]] sycl::ext::oneapi::experimental::external_semaphore imported() const
            {
                return imported_;
            }

        private:
            sycl::queue queue_;
            VulkanSemaphore semaphore_;
            sycl::ext::oneapi::experimental::external_semaphore imported_;
    };
} // namespace VulkanInterop
