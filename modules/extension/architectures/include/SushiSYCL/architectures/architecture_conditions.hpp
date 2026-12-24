/**************************************************************************/
/* architecture_conditions.hpp                                            */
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
 * @file architecture_conditions.hpp
 * @brief Tells whether an architecture meets a condition of the functions `if_architecture_is`.
 * @author Mustafa Garip
 * @see modules/extension/architectures/README.md
 */

#pragma once

#include <SushiSYCL/architectures/arch_category.hpp>
#include <SushiSYCL/architectures/architecture.hpp>
#include <SushiSYCL/architectures/listed_architecture.hpp>
#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

namespace SushiSYCL::Extension
{
    using Architecture = sycl::ext::oneapi::experimental::architecture;
    using ArchitectureCategory = sycl::ext::oneapi::experimental::arch_category;

    /// @brief Is the architecture this pass compiles for, `unknown` where the pass serves several.
    inline constexpr Architecture K_PASS_ARCHITECTURE =
        listed_architecture(target_architecture_v<CurrentTarget>);

    /// @brief Returns whether @p left and @p right are of one family.
    [[nodiscard]] constexpr bool are_related(Architecture left, Architecture right) noexcept
    {
        return architecture_family(static_cast<std::uint64_t>(left)) ==
               architecture_family(static_cast<std::uint64_t>(right));
    }

    /// @brief Is true when this pass compiles for one of @p Listed.
    template <Architecture... Listed>
    inline constexpr bool is_one_of_v = ((K_PASS_ARCHITECTURE == Listed) || ...);

    /// @brief Is true when this pass compiles for a member of one of @p Listed.
    template <ArchitectureCategory... Listed>
    inline constexpr bool is_in_one_of_v = (is_in_category(K_PASS_ARCHITECTURE, Listed) || ...);

    /// @brief Is true when this pass compiles for a relative of @p Bound that is older.
    template <Architecture Bound>
    inline constexpr bool is_below_v =
        are_related(K_PASS_ARCHITECTURE, Bound) && K_PASS_ARCHITECTURE < Bound;

    /// @brief Is true when this pass compiles for a relative of @p Bound that is newer.
    template <Architecture Bound>
    inline constexpr bool is_above_v =
        are_related(K_PASS_ARCHITECTURE, Bound) && K_PASS_ARCHITECTURE > Bound;

    /// @brief Is true when this pass compiles for @p First, @p Last or a relative between them.
    template <Architecture First, Architecture Last>
    struct IsBetween
    {
            static_assert(are_related(First, Last),
                          "Two architectures bound a range only within one family.");

            /// @brief Is the answer.
            static constexpr bool value = (is_one_of_v<First> || is_above_v<First>) &&
                                          (is_one_of_v<Last> || is_below_v<Last>);
    };
} // namespace SushiSYCL::Extension
