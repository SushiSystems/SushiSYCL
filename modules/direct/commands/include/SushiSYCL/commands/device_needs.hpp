/**************************************************************************/
/* device_needs.hpp                                                       */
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
 * @file device_needs.hpp
 * @brief Declares DeviceNeeds, what a device must have to run a kernel.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace SushiSYCL
{
    /// @brief Says how surely the parts of a launch must go on: 0 is weakly parallel, 1 parallel and
    /// 2 concurrent.
    struct ProgressNeeds
    {
            std::uint8_t work_group = 0; /**< Is for the work-groups. */
            std::uint8_t sub_group = 0;  /**< Is for the sub-groups of a work-group. */
            std::uint8_t work_item = 0;  /**< Is for the work-items of a sub-group. */

            /// @brief Returns whether every device goes on surely enough.
            [[nodiscard]] constexpr bool is_empty() const noexcept
            {
                return work_group == 0 && sub_group == 0 && work_item == 0;
            }
    };

    /// @brief Says what a device must have to run a kernel.
    struct DeviceNeeds
    {
            std::uint32_t sub_group_size = 0; /**< Fixes the work-items of a sub-group; 0 leaves the
                                                 size to the device. */
            const char* const* flags = nullptr; /**< Names queries the device answers with true. */
            std::size_t flag_count = 0;         /**< Counts them. */
            ProgressNeeds progress{};           /**< Says how surely the launch goes on. */

            /// @brief Returns whether every device will do.
            [[nodiscard]] constexpr bool is_empty() const noexcept
            {
                return sub_group_size == 0 && flag_count == 0 && progress.is_empty();
            }
    };
} // namespace SushiSYCL
