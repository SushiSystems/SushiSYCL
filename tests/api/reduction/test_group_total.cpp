/**************************************************************************/
/* test_group_total.cpp                                                   */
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
 * @file test_group_total.cpp
 * @brief Tests that the groups of a kernel finish its reductions.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/group_total.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <type_traits>
#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/reduction.hpp>
#include <SushiSYCL/reduction/term_pack.hpp>

using SushiSYCL::ScratchMemory;
using namespace SushiSYCL::Api;

TEST(Small_GroupTotal, WritesTheVariableOnceTheLastGroupHasCome)
{
    constexpr std::uint64_t K_GROUPS = 40;
    std::int64_t variable = 1000;
    const auto sums = sycl::reduction(&variable, sycl::plus<>());
    const TermPack<std::remove_const_t<decltype(sums)>> terms(sums);
    GroupTotal<std::remove_const_t<decltype(terms)>> total(terms, K_GROUPS);
    std::vector<std::uint32_t> counters(total.scratch_size().counters, 0);
    std::vector<std::int64_t> values(total.scratch_size().bytes / sizeof(std::int64_t));
    total.take_scratch(ScratchMemory{counters.data(), values.data()});
    for (std::uint64_t group = K_GROUPS; group-- > 0;)
    {
        EXPECT_EQ(variable, 1000);
        auto partial = terms.start();
        terms.with_reducers(partial,
                            [group](auto& sum)
                            {
                                sum += static_cast<std::int64_t>(group);
                            });
        total.add_group(group, partial);
    }
    EXPECT_EQ(variable, 1000 + 780);
}
