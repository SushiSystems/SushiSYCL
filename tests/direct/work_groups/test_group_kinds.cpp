/**************************************************************************/
/* test_group_kinds.cpp                                                   */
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
 * @file test_group_kinds.cpp
 * @brief Tests the numbers of a sub-group.
 * @author Mustafa Garip
 * @see tests/direct/work_groups/README.md
 */

#include <SushiSYCL/work_groups/group_kinds.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "one_group.hpp"

using SushiSYCL::SubGroup;

static_assert(SushiSYCL::names_group_v<SushiSYCL::WorkGroup>);
static_assert(SushiSYCL::names_group_v<SubGroup>);
static_assert(!SushiSYCL::names_group_v<int>);

TEST(Small_SubGroup, KnowsItsPlaceAndItsSize)
{
    const auto numbers = results_in_group(40,
                                          [](std::uint64_t)
                                          {
                                              return std::array<std::uint32_t, 4>{
                                                  SubGroup::id(), SubGroup::count(),
                                                  SubGroup::local_id(), SubGroup::size()};
                                          });
    EXPECT_EQ(numbers[31], (std::array<std::uint32_t, 4>{0, 2, 31, SubGroup::max_size()}));
    EXPECT_EQ(numbers[35], (std::array<std::uint32_t, 4>{1, 2, 3, 8}));
}
