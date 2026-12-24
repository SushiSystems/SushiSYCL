/**************************************************************************/
/* spirv_sizes.hpp                                                        */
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
 * @file spirv_sizes.hpp
 * @brief Declares SpirvSizes, which hands the group sizes a kernel fixes to the driver.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::TargetSpirv
{
    /// @brief Does nothing; `sushisycl++` drops each call and gives the kernel the execution mode
    /// `LocalSize` with the numbers in the function's name.
    template <std::uint32_t Columns, std::uint32_t Rows, std::uint32_t Slices>
    [[gnu::noinline, clang::optnone]] void required_group_size() noexcept
    {
    }

    /// @brief Does nothing; `sushisycl++` drops each call and gives the kernel the execution mode
    /// `SubgroupSize` with the number in the function's name.
    template <std::uint32_t Size>
    [[gnu::noinline, clang::optnone]] void required_sub_group_size() noexcept
    {
    }

    /// @brief Leaves the sizes a kernel fixes as calls of functions named for them.
    struct SpirvSizes
    {
            /// @brief Names the size of the kernel's work-groups.
            template <std::uint32_t Slices, std::uint32_t Rows, std::uint32_t Columns>
            [[gnu::always_inline]] static void fix_group_size() noexcept
            {
                required_group_size<Columns, Rows, Slices>();
            }

            /// @brief Names the size of the kernel's sub-groups.
            template <std::uint32_t Size>
            [[gnu::always_inline]] static void fix_sub_group_size() noexcept
            {
                required_sub_group_size<Size>();
            }
    };
} // namespace SushiSYCL::TargetSpirv
