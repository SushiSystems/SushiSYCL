/**************************************************************************/
/* vulkan_instance.hpp                                                    */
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
 * @file vulkan_instance.hpp
 * @brief Declares the loaded Vulkan library with its functions.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <array>
#include <memory>
#include <string>

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

#include "vulkan_declarations.hpp"
#include "vulkan_functions.hpp"

namespace VulkanInterop
{
    struct OpenedVulkan;

    /// @brief Keeps Vulkan loaded and one instance of it alive.
    class VulkanInstance final
    {
        public:
            /// @brief Names a GPU the same way to every interface of its driver.
            using Uuid = std::array<unsigned char, 16>;

            /// @brief Returns a function by its name, or null without one.
            using LookUp = void* (*)(Vulkan::Instance, const char*);

            /// @brief Loads Vulkan 1.2, or says why the machine has none.
            [[nodiscard]] static OpenedVulkan open();

            /// @brief Takes over @p instance of @p library, whose functions are in @p functions.
            VulkanInstance(SushiSYCL::DynamicLibrary library, LookUp look_up,
                           Vulkan::Instance instance, const VulkanFunctions& functions);
            VulkanInstance(const VulkanInstance&) = delete;
            VulkanInstance& operator=(const VulkanInstance&) = delete;
            VulkanInstance(VulkanInstance&&) = delete;
            VulkanInstance& operator=(VulkanInstance&&) = delete;
            ~VulkanInstance();

            /// @brief Returns the functions every test calls.
            [[nodiscard]] const VulkanFunctions& functions() const noexcept
            {
                return functions_;
            }

            /// @brief Returns the function @p name of an extension, or null without it.
            [[nodiscard]] void* function(const char* name) const
            {
                return look_up_(instance_, name);
            }

            /// @brief Returns the GPU @p uuid names, or null when Vulkan does not see it.
            [[nodiscard]] Vulkan::PhysicalDevice find_gpu(const Uuid& uuid) const;

        private:
            SushiSYCL::DynamicLibrary library_;
            LookUp look_up_;
            Vulkan::Instance instance_;
            VulkanFunctions functions_;
    };

    /// @brief Holds an instance of Vulkan, or why there is none.
    struct OpenedVulkan
    {
            std::shared_ptr<const VulkanInstance> instance; /**< Is null without Vulkan. */
            std::string problem;                            /**< Says what is missing. */
    };
} // namespace VulkanInterop
