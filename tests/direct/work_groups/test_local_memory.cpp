/**************************************************************************/
/* test_local_memory.cpp                                                  */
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
 * @file test_local_memory.cpp
 * @brief Tests that a group shares its local memory.
 * @author Mustafa Garip
 * @see tests/direct/work_groups/README.md
 */

#include <SushiSYCL/work_groups/local_memory.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>

#include <SushiSYCL/work_groups/barrier.hpp>

#include "one_group.hpp"

TEST(Small_LocalMemory, IsSharedByTheGroupAndNewForEveryCall)
{
    const auto answers = results_in_group(
        40,
        [](std::uint64_t self)
        {
            auto& first = SushiSYCL::local_memory<std::uint64_t[40]>(SushiSYCL::WorkGroup());
            auto& second = SushiSYCL::local_memory<std::uint64_t[40]>(SushiSYCL::WorkGroup());
            first[self] = self;
            second[self] = self * 2;
            SushiSYCL::barrier(SushiSYCL::WorkGroup());
            const std::uint64_t other = 39 - self;
            return first[other] == other && second[other] == other * 2 ? 1 : 0;
        });
    EXPECT_EQ(std::ranges::count(answers, 1), 40);
}
