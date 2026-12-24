/**************************************************************************/
/* compile_launch_request.cpp                                             */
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
 * @file compile_launch_request.cpp
 * @brief Checks at compile time that a program and the library agree on a request.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/launch_request.hpp>

#include <type_traits>

using SushiSYCL::LaunchRequest;

static_assert(std::is_standard_layout_v<LaunchRequest>);
static_assert(std::is_trivially_copyable_v<LaunchRequest>);
static_assert(LaunchRequest{}.global_size.counts[2] == 1);
static_assert(LaunchRequest{}.local_size.is_empty());
static_assert(!LaunchRequest{}.runs_together);
