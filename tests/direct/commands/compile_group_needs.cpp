/**************************************************************************/
/* compile_group_needs.cpp                                                */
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
 * @file compile_group_needs.cpp
 * @brief Checks which work-groups a kernel takes.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/group_needs.hpp>

using SushiSYCL::GroupNeeds;

namespace GroupNeedsChecks
{
    inline constexpr GroupNeeds K_ANY{};
    inline constexpr GroupNeeds K_FIXED{2, {{1, 4, 8}}, {{0, 0, 0}}, 0};
    inline constexpr GroupNeeds K_LIMITED{3, {{0, 0, 0}}, {{2, 4, 8}}, 0};
    inline constexpr GroupNeeds K_COUNTED{0, {{0, 0, 0}}, {{0, 0, 0}}, 64};
} // namespace GroupNeedsChecks

using namespace GroupNeedsChecks;

static_assert(!K_ANY.runs_together);
static_assert(!K_ANY.fixes_size() && K_ANY.takes({{1, 1, 1024}}));
static_assert(K_FIXED.fixes_size() && K_FIXED.takes({{1, 4, 8}}));
static_assert(!K_FIXED.takes({{1, 8, 4}}) && !K_FIXED.takes({{1, 4, 4}}));
static_assert(!K_LIMITED.fixes_size() && K_LIMITED.takes({{2, 1, 8}}));
static_assert(!K_LIMITED.takes({{4, 1, 1}}));
static_assert(K_COUNTED.takes({{4, 4, 4}}) && !K_COUNTED.takes({{4, 4, 5}}));
