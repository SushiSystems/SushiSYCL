/**************************************************************************/
/* test_final_data.cpp                                                    */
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
 * @file test_final_data.cpp
 * @brief Tests where the data of a buffer goes at its end.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/buffer.hpp>

#include <gtest/gtest.h>

#include <iterator>
#include <memory>
#include <vector>

#include <SushiSYCL/accessors/host_accessor.hpp>

namespace
{
    using Numbers = std::vector<int>;

    /// @brief Writes 10, 11, ... to the elements of @p buffer.
    void write_all(sycl::buffer<int>& buffer)
    {
        int next = 10;
        for (int& number : sycl::host_accessor(buffer, sycl::write_only))
        {
            number = next++;
        }
    }
} // namespace

TEST(Small_BufferFinalData, GoesBackToTheElementsOfTheProgram)
{
    Numbers numbers(3);
    {
        sycl::buffer buffer(numbers);
        write_all(buffer);
    }
    EXPECT_EQ(numbers, (Numbers{10, 11, 12}));
}

TEST(Small_BufferFinalData, GoesToAnotherPlaceInstead)
{
    Numbers numbers(3);
    std::vector<long> others;
    {
        sycl::buffer buffer(numbers.begin(), numbers.end());
        buffer.set_final_data(std::back_inserter(others));
        write_all(buffer);
    }
    EXPECT_EQ(numbers, Numbers(3));
    EXPECT_EQ(others, (std::vector<long>{10, 11, 12}));
}

TEST(Small_BufferFinalData, GoesToWhatAWeakPointerNamesIfThatIsThere)
{
    const auto number = std::make_shared<int>(1);
    auto gone = std::make_shared<int>(2);
    {
        sycl::buffer<int> kept(1);
        sycl::buffer<int> lost(1);
        kept.set_final_data(std::weak_ptr<int>(number));
        lost.set_final_data(std::weak_ptr<int>(gone));
        write_all(kept);
        write_all(lost);
        gone.reset();
    }
    EXPECT_EQ(*number, 10);
}

TEST(Small_BufferFinalData, GoesToTheArrayASharedPointerNames)
{
    const std::shared_ptr<int[]> numbers(new int[3]());
    {
        sycl::buffer<int> buffer(3);
        buffer.set_final_data(numbers);
        write_all(buffer);
    }
    EXPECT_EQ(Numbers(numbers.get(), numbers.get() + 3), (Numbers{10, 11, 12}));
}

TEST(Small_BufferFinalData, GoesNowhereWhenTheProgramSaysSo)
{
    Numbers numbers(3);
    std::vector<int> others(3);
    {
        sycl::buffer buffer(numbers.begin(), numbers.end());
        sycl::buffer other(others.begin(), others.end());
        buffer.set_final_data(numbers.begin());
        buffer.set_final_data(nullptr);
        other.set_final_data(others.data());
        other.set_write_back(false);
        write_all(buffer);
        write_all(other);
    }
    EXPECT_EQ(numbers, Numbers(3));
    EXPECT_EQ(others, Numbers(3));
}

TEST(Small_BufferFinalData, StaysAwayWhenNobodyWroteTheBuffer)
{
    Numbers numbers{1, 2, 3};
    Numbers others(3);
    {
        sycl::buffer buffer(numbers);
        buffer.set_final_data(others.begin());
        const sycl::host_accessor held(buffer, sycl::read_only);
    }
    EXPECT_EQ(others, Numbers(3));
}

TEST(Small_BufferFinalData, WaitsForTheLastCopyOfTheBuffer)
{
    Numbers numbers(3);
    Numbers others(3);
    {
        sycl::buffer<int> last(0);
        {
            sycl::buffer buffer(numbers.begin(), numbers.end());
            buffer.set_final_data(others.begin());
            write_all(buffer);
            last = buffer;
        }
        EXPECT_EQ(others, Numbers(3));
    }
    EXPECT_EQ(others, (Numbers{10, 11, 12}));
}
