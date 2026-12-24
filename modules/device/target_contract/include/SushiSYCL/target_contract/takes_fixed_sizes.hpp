/**************************************************************************/
/* takes_fixed_sizes.hpp                                                   */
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
 * @file takes_fixed_sizes.hpp
 * @brief Declares takes_fixed_sizes_v, true for a target that takes sizes fixed by a kernel.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <type_traits>

namespace SushiSYCL
{
    /// @brief Is true for a target that a kernel can tell the sizes of its groups.
    template <typename Target, typename = void>
    inline constexpr bool takes_fixed_sizes_v = false;

    /// @brief Asks for a function for the work-group, slowest dimension first, and the sub-group.
    template <typename Target>
    inline constexpr bool takes_fixed_sizes_v<
        Target, std::void_t<decltype(Target::template fix_group_size<1, 1, 1>()),
                            decltype(Target::template fix_sub_group_size<1>())>> = true;
} // namespace SushiSYCL
