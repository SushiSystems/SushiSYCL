/**************************************************************************/
/* test_bit_functions.cpp                                                 */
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
 * @file test_bit_functions.cpp
 * @brief Tests the questions about the bits of a number against the standard library.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/bit_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include <SushiSYCL/device_math/half.hpp>

namespace DeviceMath = SushiSYCL::DeviceMath;
using DeviceMath::Half;
using DeviceMath::number_of;

namespace
{
    /// @brief Holds numbers of every class: zeros, small, common and large ones and no numbers.
    template <typename Number>
    class Small_BitFunctions : public ::testing::Test
    {
        protected:
            using Limits = std::numeric_limits<Number>;

            const Number numbers_[13] = {
                Number(0),           -Number(0),          Limits::denorm_min(),
                Limits::min() / 3,   Limits::min(),       Number(-0.75),
                Number(1),           Number(1000.5),      -Limits::max(),
                Limits::infinity(),  -Limits::infinity(), Limits::quiet_NaN(),
                -Limits::quiet_NaN()};
    };

    using WideNumbers = ::testing::Types<float, double>;
} // namespace

TYPED_TEST_SUITE(Small_BitFunctions, WideNumbers);

TYPED_TEST(Small_BitFunctions, ClassifyAsTheStandardLibraryDoes)
{
    for (const TypeParam number : this->numbers_)
    {
        SCOPED_TRACE(number);
        EXPECT_EQ(DeviceMath::IsNan{}(number), std::isnan(number));
        EXPECT_EQ(DeviceMath::IsInf{}(number), std::isinf(number));
        EXPECT_EQ(DeviceMath::IsFinite{}(number), std::isfinite(number));
        EXPECT_EQ(DeviceMath::IsNormal{}(number), std::isnormal(number));
        EXPECT_EQ(DeviceMath::SignBit{}(number), std::signbit(number));
    }
}

TYPED_TEST(Small_BitFunctions, FindTheExponentAsTheStandardLibraryDoes)
{
    for (const TypeParam number : this->numbers_)
    {
        SCOPED_TRACE(number);
        const TypeParam exponent = DeviceMath::Logb{}(number);
        const bool is_nan = std::isnan(number);
        EXPECT_EQ(std::isnan(exponent), is_nan);
        EXPECT_TRUE(is_nan || exponent == std::logb(number));
        const bool is_ordinary = std::isfinite(number) && number != 0;
        EXPECT_TRUE(!is_ordinary || DeviceMath::Ilogb{}(number) == std::ilogb(number));
    }
}

TYPED_TEST(Small_BitFunctions, StepToTheNextNumberAsTheStandardLibraryDoes)
{
    for (const TypeParam from : this->numbers_)
    {
        for (const TypeParam to : this->numbers_)
        {
            SCOPED_TRACE(::testing::Message() << from << " to " << to);
            const TypeParam next = DeviceMath::Nextafter{}(from, to);
            const TypeParam expected = std::nextafter(from, to);
            EXPECT_EQ(std::isnan(next), std::isnan(expected));
            EXPECT_TRUE(std::isnan(expected) || next == expected);
            EXPECT_TRUE(std::isnan(expected) || std::signbit(next) == std::signbit(expected));
        }
    }
}

static_assert(DeviceMath::IsNan{}(number_of<Half>(0x7C01)));
static_assert(DeviceMath::IsInf{}(number_of<Half>(0xFC00)));
static_assert(DeviceMath::IsFinite{}(number_of<Half>(0x7BFF)));
static_assert(!DeviceMath::IsNormal{}(number_of<Half>(0x03FF)));
static_assert(DeviceMath::IsNormal{}(number_of<Half>(0x0400)));
static_assert(DeviceMath::SignBit{}(-Half(0)));

static_assert(DeviceMath::Ilogb{}(Half(0.75F)) == -1);
static_assert(DeviceMath::Ilogb{}(number_of<Half>(0x0001)) == -24);
static_assert(DeviceMath::Ilogb{}(0.0F) == std::numeric_limits<int>::min());
static_assert(DeviceMath::Ilogb{}(number_of<float>(0x7F800000U)) ==
              std::numeric_limits<int>::max());
static_assert(DeviceMath::Logb{}(Half(5)) == 2);

static_assert(DeviceMath::Nextafter{}(Half(1), Half(2)) == number_of<Half>(0x3C01));
static_assert(DeviceMath::Nextafter{}(Half(0), Half(-1)) == number_of<Half>(0x8001));

static_assert(DeviceMath::bits_of(DeviceMath::QuietNan<float>{}(5U)) == 0x7FC00005U);
static_assert(DeviceMath::bits_of(DeviceMath::QuietNan<Half>{}(0xFFFF)) == 0x7FFF);
