/**************************************************************************/
/* shared_gpu_test.hpp                                                    */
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
 * @file shared_gpu_test.hpp
 * @brief Opens one GPU with SYCL and with Vulkan for a test.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <gtest/gtest.h>

#include <memory>
#include <optional>

#include <sycl/sycl.hpp>

#include "vulkan_device.hpp"
#include "vulkan_instance.hpp"

namespace VulkanInterop
{
    /// @brief Skips the test on a machine without a GPU that both interfaces can share.
    class SharedGpuTest : public testing::Test
    {
        protected:
            void SetUp() override
            {
                const OpenedVulkan vulkan = VulkanInstance::open();
                if (vulkan.instance == nullptr)
                {
                    GTEST_SKIP() << vulkan.problem;
                }
                for (const sycl::device& gpu :
                     sycl::device::get_devices(sycl::info::device_type::gpu))
                {
                    if (open(vulkan.instance, gpu))
                    {
                        return;
                    }
                }
                GTEST_SKIP() << "no GPU of this machine shares memory and semaphores with Vulkan";
            }

            /// @brief Returns the GPU as Vulkan knows it.
            [[nodiscard]] const VulkanDevice& vulkan() const
            {
                return *vulkan_;
            }

            /// @brief Returns a queue of the GPU that keeps the order of its commands.
            [[nodiscard]] sycl::queue& queue()
            {
                return *queue_;
            }

        private:
            /// @brief Opens @p gpu when both interfaces can share it, and says whether they can.
            bool open(const std::shared_ptr<const VulkanInstance>& instance,
                      const sycl::device& gpu)
            {
                if (!gpu.has(sycl::aspect::ext_oneapi_external_memory_import) ||
                    !gpu.has(sycl::aspect::ext_oneapi_external_semaphore_import) ||
                    !gpu.has(sycl::aspect::ext_intel_device_info_uuid))
                {
                    return false;
                }
                const Vulkan::PhysicalDevice found =
                    instance->find_gpu(gpu.get_info<sycl::ext::intel::info::device::uuid>());
                if (found == nullptr)
                {
                    return false;
                }
                vulkan_ = std::make_unique<VulkanDevice>(instance, found);
                queue_.emplace(gpu, sycl::property::queue::in_order{});
                return true;
            }

            std::unique_ptr<VulkanDevice> vulkan_;
            std::optional<sycl::queue> queue_;
    };
} // namespace VulkanInterop
