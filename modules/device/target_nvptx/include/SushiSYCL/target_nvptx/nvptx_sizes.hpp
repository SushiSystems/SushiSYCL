/**************************************************************************/
/* nvptx_sizes.hpp                                                        */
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
 * @file nvptx_sizes.hpp
 * @brief Declares NvptxSizes, which writes a kernel's block size into its PTX.
 * @author Mustafa Garip
 * @see modules/device/target_nvptx/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::TargetNvptx
{
    /// @brief Leaves the sizes a kernel fixes as comments, which `sushisycl++` reads.
    struct NvptxSizes
    {
            /// @brief Names the block size; the driver writes `.reqntid` with it.
            template <std::uint32_t Slices, std::uint32_t Rows, std::uint32_t Columns>
            [[gnu::always_inline]] static void fix_group_size() noexcept
            {
                asm volatile("// sushisycl.required_group_size %0 %1 %2"
                             :
                             : "i"(Columns), "i"(Rows), "i"(Slices));
            }

            /// @brief Takes the size of the sub-groups, which is that of a warp in every kernel.
            template <std::uint32_t Size>
            static void fix_sub_group_size() noexcept
            {
            }
    };
} // namespace SushiSYCL::TargetNvptx
