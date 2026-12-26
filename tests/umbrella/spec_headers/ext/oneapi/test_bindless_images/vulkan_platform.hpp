/**************************************************************************/
/* vulkan_platform.hpp                                                    */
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
 * @file vulkan_platform.hpp
 * @brief Declares what of Vulkan depends on the operating system.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <array>
#include <cstdint>

namespace VulkanInterop
{
    /// @brief Names Vulkan's library and the way this operating system shares its objects.
    struct VulkanPlatform
    {
            const char* library;                   /**< Is the file name of the loader. */
            std::array<const char*, 2> extensions; /**< Export memory and semaphores. */
            std::uint32_t handle_kind;             /**< Is the same bit for both of them. */
    };

    /// @brief Returns the answers of this operating system.
    [[nodiscard]] VulkanPlatform vulkan_platform() noexcept;
} // namespace VulkanInterop
