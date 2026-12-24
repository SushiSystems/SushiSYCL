/**************************************************************************/
/* compile_progress_rules.cpp                                             */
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
 * @file compile_progress_rules.cpp
 * @brief Checks how promises combine from one scope to a broader one.
 * @author Mustafa Garip
 * @see tests/extension/forward_progress/README.md
 */

#include <SushiSYCL/forward_progress/progress_rules.hpp>

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::execution_scope;
using experimental::forward_progress_guarantee;
using SushiSYCL::ProgressNeeds;
using SushiSYCL::Extension::raise_progress;
using SushiSYCL::Extension::strength_of;

namespace ProgressRulesChecks
{
    /// @brief Returns what a promise of strength 1 for @p Scope relative to @p Coordination asks for
    /// beside a sub-group that goes on concurrently.
    template <execution_scope Scope, execution_scope Coordination>
    constexpr ProgressNeeds raised()
    {
        ProgressNeeds needs{0, 2, 0};
        raise_progress<Scope, Coordination>(needs, 1);
        return needs;
    }

    /// @brief Returns whether @p needs asks for these strengths.
    constexpr bool asks(ProgressNeeds needs, int work_group, int sub_group, int work_item)
    {
        return needs.work_group == work_group && needs.sub_group == sub_group &&
               needs.work_item == work_item;
    }
} // namespace ProgressRulesChecks

using namespace ProgressRulesChecks;

static_assert(strength_of(forward_progress_guarantee::weakly_parallel) == 0);
static_assert(strength_of(forward_progress_guarantee::parallel) == 1);
static_assert(strength_of(forward_progress_guarantee::concurrent) == 2);

static_assert(asks(raised<execution_scope::work_group, execution_scope::root_group>(), 1, 2, 0));
static_assert(asks(raised<execution_scope::sub_group, execution_scope::work_group>(), 0, 2, 0));
static_assert(asks(raised<execution_scope::work_item, execution_scope::sub_group>(), 0, 2, 1));
static_assert(asks(raised<execution_scope::work_item, execution_scope::root_group>(), 1, 2, 1));
