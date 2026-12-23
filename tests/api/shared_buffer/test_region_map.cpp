/**************************************************************************/
/* test_region_map.cpp                                                    */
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
 * @file test_region_map.cpp
 * @brief Tests which copies are current and who waits for whom.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/region_map.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <vector>

#include "region_history.hpp"

using namespace SushiSYCL::Api;

namespace
{
    /// @brief Is the memory of a device.
    inline constexpr MemoryId K_DEVICE = K_FIRST_DEVICE_MEMORY;

    /// @brief Is a map of 16 bytes with users whose lanes have nothing to do with each other.
    class RegionMapOfSteps
    {
        public:
            /// @brief Enters a user of @p access in a lane of its own and returns its number.
            std::size_t enter(const RegionAccess& access)
            {
                std::vector<HistoryStep> replaced;
                map.make_room(access.bytes, replaced);
                map.enter(access, HistoryStep(ended, count, static_cast<int>(count)), replaced);
                return count++;
            }

            /// @brief Returns whom @p access waits for.
            std::vector<std::size_t> earlier_than(const RegionAccess& access) const
            {
                std::vector<std::size_t> numbers;
                map.visit_earlier(access,
                                  [&numbers](const HistoryStep& step)
                                  {
                                      numbers.push_back(step.number());
                                  });
                return numbers;
            }

            RegionMap<HistoryStep> map{16};
            std::shared_ptr<std::vector<char>> ended =
                std::make_shared<std::vector<char>>(64, char{0});
            std::size_t count = 0;
    };

    using Numbers = std::vector<std::size_t>;
} // namespace

TEST(Small_RegionMap, LetsEveryStepOfARandomHistoryReadWhatItShould)
{
    int mistakes = 0;
    for (unsigned int seed = 0; seed < 40; ++seed)
    {
        mistakes += RegionHistory(seed).run(30);
    }
    EXPECT_EQ(mistakes, 0);
}

TEST(Small_RegionMap, LetsReadersWaitForTheWriterAlone)
{
    RegionMapOfSteps steps;
    const std::size_t writer = steps.enter({{0, 16}, K_DEVICE, true});
    const std::size_t first = steps.enter({{0, 8}, K_DEVICE, false});
    EXPECT_EQ(steps.earlier_than({{0, 8}, K_DEVICE, false}), Numbers{writer});
    EXPECT_EQ(steps.earlier_than({{0, 8}, K_DEVICE, true}), (Numbers{writer, first}));
}

TEST(Small_RegionMap, KeepsUsersOfDifferentBytesApart)
{
    RegionMapOfSteps steps;
    steps.enter({{0, 8}, K_DEVICE, true});
    EXPECT_EQ(steps.earlier_than({{8, 16}, K_DEVICE, true}), Numbers{});
    EXPECT_EQ(steps.earlier_than({{7, 9}, K_DEVICE, true}), Numbers{0});
}

TEST(Small_RegionMap, NamesOnlyWrittenBytesAsMissing)
{
    RegionMapOfSteps steps;
    EXPECT_TRUE(steps.map.missing({0, 16}, K_DEVICE).empty());
    steps.enter({{4, 8}, K_HOST_MEMORY, true});
    const auto missing = steps.map.missing({0, 16}, K_DEVICE);
    ASSERT_EQ(missing.size(), 1U);
    EXPECT_EQ(missing[0].bytes, (ByteRange{4, 8}));
    EXPECT_EQ(missing[0].source, K_HOST_MEMORY);
    EXPECT_TRUE(steps.map.missing({0, 16}, K_HOST_MEMORY).empty());
}

TEST(Small_RegionMap, NamesNeighboursFromOneSourceTogether)
{
    RegionMapOfSteps steps;
    steps.enter({{0, 8}, K_DEVICE, true});
    steps.enter({{8, 16}, K_DEVICE, true});
    const auto missing = steps.map.missing({2, 14}, K_HOST_MEMORY);
    ASSERT_EQ(missing.size(), 1U);
    EXPECT_EQ(missing[0].bytes, (ByteRange{2, 14}));
    EXPECT_EQ(missing[0].behind.size(), 2U);
}

TEST(Small_RegionMap, TakesDataFromTheHostRatherThanFromAnotherDevice)
{
    RegionMapOfSteps steps;
    steps.enter({{0, 16}, K_DEVICE, true});
    std::vector<HistoryStep> replaced;
    steps.map.make_room({0, 16}, replaced);
    steps.map.enter_copy({0, 16}, K_HOST_MEMORY, std::nullopt);
    const auto missing = steps.map.missing({0, 16}, K_DEVICE + 1);
    ASSERT_EQ(missing.size(), 1U);
    EXPECT_EQ(missing[0].source, K_HOST_MEMORY);
    EXPECT_TRUE(missing[0].behind.empty());
}

TEST(Small_RegionMap, JoinsItsRegionsUnderAWriterOfAllBytes)
{
    RegionMapOfSteps steps;
    steps.enter({{2, 5}, K_DEVICE, false});
    steps.enter({{7, 9}, K_DEVICE, true});
    EXPECT_EQ(steps.map.count(), 5U);
    steps.enter({{0, 16}, K_DEVICE, true});
    EXPECT_EQ(steps.map.count(), 1U);
}

TEST(Small_RegionMap, ForgetsReadersThatHaveEnded)
{
    RegionMapOfSteps steps;
    for (std::size_t reader = 0; reader < 50; ++reader)
    {
        (*steps.ended)[steps.enter({{0, 16}, K_DEVICE, false})] = 1;
    }
    EXPECT_LT(steps.earlier_than({{0, 16}, K_DEVICE, true}).size(), 20U);
}

TEST(Small_RegionMap, HoldsNothingForABufferWithoutBytes)
{
    RegionMap<HistoryStep> map(0);
    std::vector<HistoryStep> replaced;
    map.start_in(K_HOST_MEMORY);
    map.make_room({0, 0}, replaced);
    map.enter({{0, 0}, K_DEVICE, true},
              HistoryStep(std::make_shared<std::vector<char>>(1, char{0}), 0, 0), replaced);
    EXPECT_EQ(map.count(), 0U);
}
