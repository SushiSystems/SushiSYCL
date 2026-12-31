/**************************************************************************/
/* test_narrow_divisor.cpp                                                */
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
 * @file test_narrow_divisor.cpp
 * @brief Tests that a prepared divisor divides as the operator does.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/narrow_divisor.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

using SushiSYCL::NarrowDivisor;

namespace
{
    /// @brief Is the largest number a `NarrowDivisor` divides.
    constexpr std::uint64_t K_LAST = NarrowDivisor::K_LIMIT - 1;

    /// @brief Returns the divisors beside each power of 2, and one between each two powers.
    std::vector<std::uint64_t> divisors_of_every_size()
    {
        std::vector<std::uint64_t> divisors{1, NarrowDivisor::K_LIMIT - 1, NarrowDivisor::K_LIMIT};
        for (std::uint64_t power = 2; power < NarrowDivisor::K_LIMIT; power *= 2)
        {
            divisors.insert(divisors.end(), {power - 1, power, power + 1, power + power / 3});
        }
        return divisors;
    }

    /// @brief Expects the quotients of @p divisor at the ends of its multiples and of the range.
    void expect_quotients_of(std::uint64_t divisor)
    {
        const NarrowDivisor prepared(divisor);
        const std::uint64_t last_multiple = K_LAST / divisor * divisor;
        for (const std::uint64_t number : {std::uint64_t{0}, divisor - 1, divisor, divisor * 2 - 1,
                                           last_multiple - 1, last_multiple, K_LAST})
        {
            if (number <= K_LAST)
            {
                EXPECT_EQ(prepared.quotient(static_cast<std::uint32_t>(number)), number / divisor)
                    << number << " / " << divisor;
            }
        }
    }
} // namespace

TEST(Small_NarrowDivisor, DividesAsTheOperatorDoes)
{
    for (const std::uint64_t divisor : divisors_of_every_size())
    {
        expect_quotients_of(divisor);
    }
}

TEST(Small_NarrowDivisor, DividesByOneWithoutADivisor)
{
    EXPECT_EQ(NarrowDivisor().quotient(static_cast<std::uint32_t>(K_LAST)), K_LAST);
}

static_assert(NarrowDivisor(7).quotient(48) == 6 && NarrowDivisor(7).quotient(49) == 7);
