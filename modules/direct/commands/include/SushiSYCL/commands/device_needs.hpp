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
    /// @brief Says what a device must have to run a kernel.
    struct DeviceNeeds
    {
            std::uint32_t sub_group_size = 0; /**< Fixes the work-items of a sub-group; 0 leaves the
                                                 size to the device. */
            const char* const* flags = nullptr; /**< Names queries the device answers with true. */
            std::size_t flag_count = 0;         /**< Counts them. */

            /// @brief Returns whether every device will do.
            [[nodiscard]] constexpr bool is_empty() const noexcept
            {
                return sub_group_size == 0 && flag_count == 0;
            }
    };
} // namespace SushiSYCL
