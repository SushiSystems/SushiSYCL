/**************************************************************************/
/* compile_is_commands.cpp                                                */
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
 * @file compile_is_commands.cpp
 * @brief Checks at compile time which types take commands.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/is_commands.hpp>

#include "../looped_commands.hpp"

namespace
{
    /// @brief Takes launches and no sets.
    struct LaunchesOnly
    {
            SushiSYCL::Status launch(const SushiSYCL::LaunchRequest& request);
    };

    /// @brief Answers with something else than a status.
    struct AnswersNothing
    {
            void launch(const SushiSYCL::LaunchRequest& request);
            void set(void* destination, SushiSYCL::SetElement element, std::size_t count);
    };
} // namespace

static_assert(SushiSYCL::is_commands_v<LoopedCommands>);
static_assert(!SushiSYCL::is_commands_v<LaunchesOnly>);
static_assert(!SushiSYCL::is_commands_v<AnswersNothing>);
static_assert(!SushiSYCL::is_commands_v<int>);
