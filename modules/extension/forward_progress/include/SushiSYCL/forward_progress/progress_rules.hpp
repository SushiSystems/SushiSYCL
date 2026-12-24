/**************************************************************************/
/* progress_rules.hpp                                                     */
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
 * @file progress_rules.hpp
 * @brief Declares how promises about progress combine across the scopes of a launch.
 * @author Mustafa Garip
 * @see modules/extension/forward_progress/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/forward_progress/execution_scope.hpp>
#include <SushiSYCL/forward_progress/forward_progress_guarantee.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Returns the strength of @p guarantee as `ProgressNeeds` counts it.
    [[nodiscard]] constexpr std::uint8_t
    strength_of(sycl::ext::oneapi::experimental::forward_progress_guarantee guarantee) noexcept
    {
        using Guarantee = sycl::ext::oneapi::experimental::forward_progress_guarantee;
        if (guarantee == Guarantee::weakly_parallel)
        {
            return 0;
        }
        return guarantee == Guarantee::parallel ? 1 : 2;
    }

    /**
     * @brief Says whether a promise for @p Scope relative to @p CoordinationScope depends on
     *        @p candidate.
     *
     * A thread goes on as surely as the weakest of those it is created through.
     */
    template <sycl::ext::oneapi::experimental::execution_scope Scope,
              sycl::ext::oneapi::experimental::execution_scope CoordinationScope>
    [[nodiscard]] constexpr bool
    depends_on(sycl::ext::oneapi::experimental::execution_scope candidate) noexcept
    {
        static_assert(Scope < CoordinationScope, "The coordination scope is the broader one.");
        return candidate >= Scope && candidate < CoordinationScope;
    }

    /// @brief Has @p needs ask for at least @p strength wherever @p Scope relative to
    /// @p CoordinationScope depends on it.
    template <sycl::ext::oneapi::experimental::execution_scope Scope,
              sycl::ext::oneapi::experimental::execution_scope CoordinationScope>
    constexpr void raise_progress(ProgressNeeds& needs, std::uint8_t strength) noexcept
    {
        using Candidate = sycl::ext::oneapi::experimental::execution_scope;
        if (depends_on<Scope, CoordinationScope>(Candidate::work_group) &&
            needs.work_group < strength)
        {
            needs.work_group = strength;
        }
        if (depends_on<Scope, CoordinationScope>(Candidate::sub_group) &&
            needs.sub_group < strength)
        {
            needs.sub_group = strength;
        }
        if (depends_on<Scope, CoordinationScope>(Candidate::work_item) &&
            needs.work_item < strength)
        {
            needs.work_item = strength;
        }
    }
} // namespace SushiSYCL::Extension
