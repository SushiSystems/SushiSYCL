/**************************************************************************/
/* compile_index64.cpp                                                    */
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
 * @file compile_index64.cpp
 * @brief Checks at compile time what an index holds and converts to.
 * @author Mustafa Garip
 * @see tests/direct/launch_shapes/README.md
 */

#include <SushiSYCL/launch_shapes/index64.hpp>

#include <cstdint>
#include <type_traits>

using SushiSYCL::Index64;

static_assert(Index64<1>(0, 0, 5'000'000'000)[0] == 5'000'000'000);
static_assert(Index64<2>(0, 3, 4)[0] == 3 && Index64<2>(0, 3, 4)[1] == 4);
static_assert(Index64<3>(2, 3, 4)[0] == 2 && Index64<3>(2, 3, 4)[2] == 4);

static_assert(std::is_convertible_v<Index64<1>, std::uint64_t>);
static_assert(!std::is_convertible_v<Index64<2>, std::uint64_t>);
static_assert("abc"[Index64<1>(0, 0, 1)] == 'b');
