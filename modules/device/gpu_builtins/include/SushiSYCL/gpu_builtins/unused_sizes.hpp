/**************************************************************************/
/* unused_sizes.hpp                                                       */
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
 * @file unused_sizes.hpp
 * @brief Declares UnusedSizes, for a target whose compiler takes no group sizes.
 * @author Mustafa Garip
 * @see modules/device/gpu_builtins/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::GpuBuiltins
{
    /// @brief Drops the sizes a kernel fixes; the library checks them at the launch.
    struct UnusedSizes
    {
            /// @brief Takes the size of the kernel's work-groups.
            template <std::uint32_t Slices, std::uint32_t Rows, std::uint32_t Columns>
            static void fix_group_size() noexcept
            {
            }

            /// @brief Takes the size of the kernel's sub-groups.
            template <std::uint32_t Size>
            static void fix_sub_group_size() noexcept
            {
            }
    };
} // namespace SushiSYCL::GpuBuiltins
