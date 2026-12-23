/**************************************************************************/
/* compile_local_memory_plan.cpp                                          */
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
 * @file compile_local_memory_plan.cpp
 * @brief Checks where a plan of local memory places what it is asked for.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#include <SushiSYCL/memory_spaces/local_memory_plan.hpp>

#include <cstddef>

namespace LocalMemoryPlanChecks
{
    using SushiSYCL::Api::LocalMemoryPlan;

    /// @brief Returns where 8 bytes aligned to 8 start behind @p first bytes.
    constexpr std::size_t start_behind(std::size_t first)
    {
        LocalMemoryPlan plan;
        static_cast<void>(plan.reserve(first, 1));
        return plan.reserve(8, 8);
    }

    /// @brief Returns the size of a plan with 3 bytes and then 8 aligned to 8.
    constexpr std::size_t size_of_two()
    {
        LocalMemoryPlan plan;
        static_cast<void>(plan.reserve(3, 1));
        static_cast<void>(plan.reserve(8, 8));
        return plan.size();
    }
} // namespace LocalMemoryPlanChecks

static_assert(LocalMemoryPlanChecks::LocalMemoryPlan().size() == 0);
static_assert(LocalMemoryPlanChecks::start_behind(0) == 0);
static_assert(LocalMemoryPlanChecks::start_behind(3) == 8);
static_assert(LocalMemoryPlanChecks::start_behind(8) == 8);
static_assert(LocalMemoryPlanChecks::size_of_two() == 16);
