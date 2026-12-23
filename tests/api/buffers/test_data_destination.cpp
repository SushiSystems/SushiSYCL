/**************************************************************************/
/* test_data_destination.cpp                                              */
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
 * @file test_data_destination.cpp
 * @brief Tests the places the data of a buffer goes to.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/data_destination.hpp>

#include <gtest/gtest.h>

#include <array>
#include <iterator>
#include <memory>
#include <vector>

using SushiSYCL::Api::final_data_to;
using SushiSYCL::Api::FinalDataCallbacks;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Hands @p contents to @p callbacks if they want them, and lets go of them.
    /// @return Whether they did.
    bool hand_over(const FinalDataCallbacks& callbacks, const void* contents)
    {
        const bool is_wanted = callbacks.is_wanted(callbacks.data);
        if (is_wanted)
        {
            callbacks.write(callbacks.data, contents);
        }
        callbacks.destroy(callbacks.data);
        return is_wanted;
    }

    /// @brief Is what a buffer holds.
    inline constexpr int K_CONTENTS[4] = {1, 2, 3, 4};
} // namespace

TEST(Small_DataDestination, WritesThroughAnIterator)
{
    std::vector<long> numbers;
    const IteratorDestination<int, std::back_insert_iterator<std::vector<long>>> destination{
        std::back_inserter(numbers), sizeof(int), 2};
    EXPECT_TRUE(hand_over(final_data_to(destination), K_CONTENTS));
    EXPECT_EQ(numbers, (std::vector<long>{2, 3}));
}

TEST(Small_DataDestination, WritesToWhatAWeakPointerNamesWhileItIsThere)
{
    auto numbers = std::make_shared<std::array<int, 2>>();
    const std::shared_ptr<int> first(numbers, numbers->data());
    const WeakDestination<int, int> destination{first, 2 * sizeof(int), 2};
    EXPECT_TRUE(hand_over(final_data_to(destination), K_CONTENTS));
    EXPECT_EQ((*numbers)[1], 4);
}

TEST(Small_DataDestination, LeavesAWeakPointerToNothingAlone)
{
    const WeakDestination<int, int> destination{std::make_shared<int>(0), 0, 1};
    EXPECT_FALSE(hand_over(final_data_to(destination), K_CONTENTS));
}

TEST(Small_DataDestination, WantsASharedCopyThatSomebodyElseShares)
{
    auto data = std::make_shared<int>(0);
    const std::shared_ptr<int> share_of_the_buffer = data;
    const SharedCopyDestination<int> destination{data};
    EXPECT_TRUE(destination.is_wanted());
    data.reset();
    EXPECT_FALSE(destination.is_wanted());
}

TEST(Small_DataDestination, AlwaysWantsTheMemoryOfTheProgram)
{
    EXPECT_TRUE(hand_over(final_data_to(OwnCopyDestination{}), K_CONTENTS));
}
