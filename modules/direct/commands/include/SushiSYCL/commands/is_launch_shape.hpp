/**************************************************************************/
/* is_launch_shape.hpp                                                    */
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
 * @file is_launch_shape.hpp
 * @brief Declares the contract of the index space of a launch.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/work_size.hpp>

namespace SushiSYCL
{
    /// @brief Is false for a type that spans no index space for the kernel.
    template <typename Candidate, typename Kernel, typename = void>
    struct IsLaunchShape : std::false_type
    {
    };

    /**
     * @brief Is true for a type that sizes a launch and calls the kernel for one of its items.
     *
     * It has `global_size()` and `local_size()`, both a `WorkSize`, and
     * `run_item(kernel, slice, row, column)` for the item at these three indices.
     */
    template <typename Candidate, typename Kernel>
    struct IsLaunchShape<Candidate, Kernel,
                         std::void_t<decltype(declared_value<const Candidate&>().global_size()),
                                     decltype(declared_value<const Candidate&>().local_size()),
                                     decltype(declared_value<const Candidate&>().run_item(
                                         declared_value<const Kernel&>(), std::uint64_t{},
                                         std::uint64_t{}, std::uint64_t{}))>>
        : std::bool_constant<
              std::is_same_v<decltype(declared_value<const Candidate&>().global_size()),
                             WorkSize> &&
              std::is_same_v<decltype(declared_value<const Candidate&>().local_size()), WorkSize> &&
              std::is_trivially_copyable_v<Candidate>>
    {
    };

    /// @brief Says whether @p Candidate is the index space of a launch of @p Kernel.
    template <typename Candidate, typename Kernel>
    inline constexpr bool is_launch_shape_v = IsLaunchShape<Candidate, Kernel>::value;
} // namespace SushiSYCL
