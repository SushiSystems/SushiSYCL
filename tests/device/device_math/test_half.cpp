/**************************************************************************/
/* test_half.cpp                                                          */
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
 * @file test_half.cpp
 * @brief Tests the arithmetic of 16-bit numbers.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/half.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/device_math/float_format.hpp>

using SushiSYCL::DeviceMath::bits_of;
using SushiSYCL::DeviceMath::Half;
using SushiSYCL::DeviceMath::number_of;

namespace
{
    /// @brief Says whether @p result is the 16-bit number nearest to @p exact.
    bool is_nearest(Half result, double exact)
    {
        return bits_of(result) == bits_of(Half(exact));
    }

    /**
     * @brief Counts the results that are not the number nearest to the exact one.
     *
     * Every 257th number stands for all of them. `double` holds the sums, differences and products
     * without an error and rounds a quotient so finely that a second rounding changes nothing.
     */
    int count_wrong_results()
    {
        int wrong = 0;
        for (std::uint32_t first = 1; first < 0x7C00; first += 257)
        {
            for (std::uint32_t second = 1; second < 0xFC00; second += 514)
            {
                const Half left = number_of<Half>(static_cast<std::uint16_t>(first));
                const Half right = number_of<Half>(static_cast<std::uint16_t>(second));
                const double x = static_cast<double>(static_cast<float>(left));
                const double y = static_cast<double>(static_cast<float>(right));
                if (y != y || y - y != 0)
                {
                    continue;
                }
                wrong += is_nearest(left + right, x + y) ? 0 : 1;
                wrong += is_nearest(left - right, x - y) ? 0 : 1;
                wrong += is_nearest(left * right, x * y) ? 0 : 1;
                wrong += is_nearest(left / right, x / y) ? 0 : 1;
            }
        }
        return wrong;
    }
} // namespace

TEST(Small_Half, RoundsEachResultToTheNearestNumber)
{
    EXPECT_EQ(count_wrong_results(), 0);
}

static_assert(sizeof(Half) == 2 && std::is_trivially_copyable_v<Half>);
static_assert(std::is_trivially_default_constructible_v<Half>);

static_assert(std::is_same_v<decltype(Half(1) + Half(1)), Half>);
static_assert(std::is_same_v<decltype(Half(1) + 1), Half>);
static_assert(std::is_same_v<decltype(1.0F * Half(1)), float>);
static_assert(std::is_same_v<decltype(Half(1) / 2.0), double>);

static_assert(Half(3) == Half(3.0F) && Half(3) == Half(3.0));
static_assert(bits_of(Half(65504)) == 0x7BFF);
static_assert(static_cast<float>(Half(0.1F)) == 0.0999755859375F);

static_assert(bits_of(-Half(0)) == 0x8000);
static_assert(+Half(2) == Half(2));
static_assert(Half(1) < Half(2) && Half(2) > Half(1) && Half(1) != Half(2));
static_assert(Half(1) <= 1 && 1.0F >= Half(1) && Half(0.5F) < 1);
static_assert(number_of<Half>(0x7E00) != number_of<Half>(0x7E00));

/// @brief Returns the number left after an operation of each kind that changes it.
constexpr Half changed()
{
    Half number(5);
    number += Half(3);
    number -= 2;
    number *= 1.5F;
    number /= Half(3);
    return number;
}
static_assert(changed() == 3);

/// @brief Says whether counting up and down returns the number before and after.
constexpr bool counts()
{
    Half number(1);
    const bool goes_up = number++ == 1 && ++number == 3;
    const bool goes_down = number-- == 3 && --number == 1;
    return goes_up && goes_down;
}
static_assert(counts());
