/**************************************************************************/
/* test_barrier.cpp                                                       */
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
 * @file test_barrier.cpp
 * @brief Tests that a barrier holds its group.
 * @author Mustafa Garip
 * @see tests/direct/work_groups/README.md
 */

#include <SushiSYCL/work_groups/barrier.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "one_group.hpp"

TEST(Small_Barrier, HoldsTheWorkGroup)
{
    int arrived = 0;
    const std::vector<int> seen = results_in_group(50,
                                                   [&arrived](std::uint64_t)
                                                   {
                                                       ++arrived;
                                                       SushiSYCL::barrier(SushiSYCL::WorkGroup());
                                                       return arrived;
                                                   });
    EXPECT_EQ(std::ranges::count(seen, 50), 50);
}

TEST(Small_Barrier, HoldsTheSubGroupAlone)
{
    int arrived = 0;
    const std::vector<int> seen = results_in_group(64,
                                                   [&arrived](std::uint64_t)
                                                   {
                                                       ++arrived;
                                                       SushiSYCL::barrier(SushiSYCL::SubGroup());
                                                       return arrived;
                                                   });
    EXPECT_EQ(std::ranges::count(seen, 32), 32);
    EXPECT_EQ(std::ranges::count(seen, 64), 32);
}
