/**************************************************************************/
/* compile_range_division.cpp                                             */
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
 * @file compile_range_division.cpp
 * @brief Checks how many groups serve a range.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/range_division.hpp>

using SushiSYCL::RangeDivision;

static_assert(RangeDivision{}.groups_for(1000) == 1);
static_assert(RangeDivision{1, 48}.groups_for(0) == 1);
static_assert(RangeDivision{1, 48}.groups_for(5) == 5);
static_assert(RangeDivision{1, 48}.groups_for(1000) == 48);
static_assert(RangeDivision{256, 640}.groups_for(257) == 2);
static_assert(RangeDivision{256, 640}.groups_for(~std::uint64_t{0}) == 640);
