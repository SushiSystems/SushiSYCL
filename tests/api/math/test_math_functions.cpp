/**************************************************************************/
/* test_math_functions.cpp                                                */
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
 * @file test_math_functions.cpp
 * @brief Tests each math function for every type, one number and several.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/math_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>

#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/vector_types/bit_cast.hpp>
#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/marray_aliases.hpp>
#include <SushiSYCL/vector_types/vec_aliases.hpp>

using sycl::half;

namespace
{
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Holds what a function returns for one number of each type and for several.
    struct Results
    {
            const char* name;
            double expected;
            float single;
            double wide;
            half narrow;
            sycl::float2 vector;
            sycl::mdouble3 array;
    };

    /// @brief Says whether @p result is @p expected but for a few roundings of its type.
    void expect_near(double result, double expected, double tolerance)
    {
        EXPECT_NEAR(result, expected, tolerance * std::fabs(expected));
    }

    /// @brief Checks the results of one function.
    void expect_agreement(const Results& results)
    {
        SCOPED_TRACE(results.name);
        expect_near(results.single, results.expected, 1e-6);
        expect_near(results.wide, results.expected, 2e-15);
        expect_near(static_cast<float>(results.narrow), results.expected, 1e-3);
        EXPECT_EQ(results.vector[0], results.single);
        EXPECT_EQ(results.vector[1], results.single);
        EXPECT_EQ(results.array[0], results.wide);
        EXPECT_EQ(results.array[2], results.wide);
    }

/// @brief Calls `sycl::name` of one operand, which every type holds exactly.
#define SY_CALL_OF_1(name, x, expected)                                                            \
    Results                                                                                        \
    {                                                                                              \
        #name, expected, sycl::name(static_cast<float>(x)), sycl::name(x), sycl::name(half(x)),    \
            sycl::name(sycl::float2(static_cast<float>(x))), sycl::name(sycl::mdouble3(x))         \
    }

/// @brief Calls `sycl::name` of two operands, which every type holds exactly.
#define SY_CALL_OF_2(name, x, y, expected)                                                         \
    Results                                                                                        \
    {                                                                                              \
        #name, expected, sycl::name(static_cast<float>(x), static_cast<float>(y)),                 \
            sycl::name(x, y), sycl::name(half(x), half(y)),                                        \
            sycl::name(sycl::float2(static_cast<float>(x)), sycl::float2(static_cast<float>(y))),  \
            sycl::name(sycl::mdouble3(x), sycl::mdouble3(y))                                       \
    }
} // namespace

TEST(Small_MathFunctions, OfOneNumberAgreeWithTheStandardLibrary)
{
    double x = 0;
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(acos, x, std::acos(x)));
    x = 1.5;
    expect_agreement(SY_CALL_OF_1(acosh, x, std::acosh(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(acospi, x, std::acos(x) / K_PI));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(asin, x, std::asin(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(asinh, x, std::asinh(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(asinpi, x, std::asin(x) / K_PI));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(atan, x, std::atan(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(atanh, x, std::atanh(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(atanpi, x, std::atan(x) / K_PI));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(cbrt, x, std::cbrt(x)));
    x = 2.25;
    expect_agreement(SY_CALL_OF_1(ceil, x, 3));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(cos, x, std::cos(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(cosh, x, std::cosh(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(cospi, x, std::cos(K_PI * x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(erf, x, std::erf(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(erfc, x, std::erfc(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(exp, x, std::exp(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(exp10, x, std::pow(10.0, x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(exp2, x, std::exp2(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(expm1, x, std::expm1(x)));
    x = -2.5;
    expect_agreement(SY_CALL_OF_1(fabs, x, 2.5));
    x = -2.25;
    expect_agreement(SY_CALL_OF_1(floor, x, -3));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(lgamma, x, std::lgamma(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(log, x, std::log(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(log10, x, std::log10(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(log1p, x, std::log1p(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(log2, x, std::log2(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(logb, x, -2));
    x = 2.5;
    expect_agreement(SY_CALL_OF_1(rint, x, 2));
    x = 2.5;
    expect_agreement(SY_CALL_OF_1(round, x, 3));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(rsqrt, x, 1 / std::sqrt(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(sin, x, std::sin(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(sinh, x, std::sinh(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(sinpi, x, std::sin(K_PI * x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(sqrt, x, std::sqrt(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(tan, x, std::tan(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(tanh, x, std::tanh(x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(tanpi, x, std::tan(K_PI * x)));
    x = 0.375;
    expect_agreement(SY_CALL_OF_1(tgamma, x, std::tgamma(x)));
    x = -2.75;
    expect_agreement(SY_CALL_OF_1(trunc, x, -2));
}

TEST(Small_MathFunctions, OfTwoNumbersAgreeWithTheStandardLibrary)
{
    double x = 0;
    double y = 0;
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(atan2, x, y, std::atan2(x, y)));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(atan2pi, x, y, std::atan2(x, y) / K_PI));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(copysign, x, y, -1.5));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(fdim, x, y, 2));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(fmax, x, y, 1.5));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(fmin, x, y, -0.5));
    x = -5.5;
    y = 1.5;
    expect_agreement(SY_CALL_OF_2(fmod, x, y, -1));
    x = 1.5;
    y = 2.0;
    expect_agreement(SY_CALL_OF_2(hypot, x, y, 2.5));
    x = 1.5;
    y = -2.5;
    expect_agreement(SY_CALL_OF_2(maxmag, x, y, -2.5));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(minmag, x, y, -0.5));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(pow, x, y, std::pow(x, y)));
    x = 1.5;
    y = -0.5;
    expect_agreement(SY_CALL_OF_2(powr, x, y, std::pow(x, y)));
    x = 5.5;
    y = 1.5;
    expect_agreement(SY_CALL_OF_2(remainder, x, y, -0.5));
}

TEST(Small_MathFunctions, MultiplyAndAdd)
{
    const sycl::float3 ones(1.0F);
    EXPECT_EQ(sycl::fma(2.0F, 3.0F, 4.0F), 10.0F);
    EXPECT_EQ(sycl::fma(half(2), half(3), half(4)), half(10));
    EXPECT_EQ(sycl::fma(ones, ones * 3.0F, ones * 4.0F)[2], 7.0F);
    EXPECT_EQ(sycl::mad(2.0, 3.0, 4.0), 10.0);
    EXPECT_EQ(sycl::mad(ones, ones, ones)[0], 2.0F);
}

TEST(Small_MathFunctions, TakeOneNumberBesideSeveral)
{
    const sycl::float2 numbers(1.0F, 5.0F);
    EXPECT_EQ(sycl::fmax(numbers, 3.0F)[0], 3.0F);
    EXPECT_EQ(sycl::fmax(numbers, 3.0F)[1], 5.0F);
    EXPECT_EQ(sycl::fmin(sycl::mdouble2(1.0, 5.0), 3.0)[1], 3.0);
}

TEST(Small_MathFunctions, TakeAnIntegerForEachNumberOrForAll)
{
    const sycl::float2 numbers(3.0F, 4.0F);
    const sycl::int2 exponents(1, 2);
    EXPECT_EQ(sycl::ldexp(1.5F, 3), 12.0F);
    EXPECT_EQ(sycl::ldexp(numbers, exponents)[1], 16.0F);
    EXPECT_EQ(sycl::ldexp(numbers, 1)[0], 6.0F);
    EXPECT_FLOAT_EQ(sycl::pown(numbers, exponents)[1], 16.0F);
    EXPECT_EQ(sycl::pown(half(-2), 3), half(-8));
    EXPECT_FLOAT_EQ(sycl::rootn(numbers, exponents)[1], 2.0F);
    EXPECT_DOUBLE_EQ(sycl::rootn(27.0, 3), 3.0);
    EXPECT_EQ(sycl::ilogb(8.0F), 3);
    EXPECT_EQ(sycl::ilogb(sycl::mhalf2(half(8), half(0.5F)))[1], -1);
}

TEST(Small_MathFunctions, WriteTheirSecondResultForEachNumber)
{
    const sycl::float2 numbers(1.25F, -5.5F);
    sycl::float2 written(0.0F);
    EXPECT_EQ(sycl::fract(numbers, &written)[1], 0.5F);
    EXPECT_EQ(written[1], -6.0F);
    EXPECT_EQ(sycl::modf(numbers, &written)[1], -0.5F);
    EXPECT_EQ(written[1], -5.0F);
    const sycl::float2 sines = sycl::sincos(numbers, &written);
    EXPECT_FLOAT_EQ(sines[0], std::sin(1.25F));
    EXPECT_FLOAT_EQ(written[1], std::cos(-5.5F));

    sycl::int2 counts(0);
    EXPECT_EQ(sycl::frexp(numbers, &counts)[1], -0.6875F);
    EXPECT_EQ(counts[1], 3);
    EXPECT_FLOAT_EQ(sycl::lgamma_r(sycl::float2(3.0F, -0.5F), &counts)[0], std::log(2.0F));
    EXPECT_EQ(counts[0], 1);
    EXPECT_EQ(counts[1], -1);
    EXPECT_EQ(sycl::remquo(sycl::float2(29.0F), sycl::float2(3.0F), &counts)[1], -1.0F);
    EXPECT_EQ(counts[0], 10);
}

TEST(Small_MathFunctions, WriteTheirSecondResultForOneNumber)
{
    double cosine = 0;
    const auto to = sycl::address_space_cast<sycl::access::address_space::private_space,
                                             sycl::access::decorated::no>(&cosine);
    EXPECT_DOUBLE_EQ(sycl::sincos(0.75, to), std::sin(0.75));
    EXPECT_DOUBLE_EQ(cosine, std::cos(0.75));
    int quotient = 0;
    EXPECT_EQ(sycl::remquo(half(29), half(3), &quotient), half(-1));
    EXPECT_EQ(quotient, 10);
}

TEST(Small_MathFunctions, NanCarriesItsCode)
{
    EXPECT_EQ(sycl::bit_cast<std::uint32_t>(sycl::nan(5U)), 0x7FC00005U);
    EXPECT_EQ(sycl::bit_cast<std::uint64_t>(sycl::nan(std::uint64_t{5})), 0x7FF8000000000005U);
    const sycl::half2 none = sycl::nan(sycl::ushort2(std::uint16_t{0}, std::uint16_t{3}));
    EXPECT_EQ(sycl::bit_cast<std::uint16_t>(half(none[1])), 0x7E03);
}

TEST(Small_MathFunctions, TakeViewsOfAVector)
{
    const sycl::float4 numbers(1.0F, 4.0F, 9.0F, 16.0F);
    const sycl::float2 roots = sycl::sqrt(numbers.hi());
    EXPECT_EQ(roots[1], 4.0F);
    EXPECT_EQ(sycl::fmax(numbers.lo(), numbers.swizzle<1, 0>())[0], 4.0F);
    EXPECT_EQ(sycl::fma(numbers.lo(), numbers.lo(), numbers.hi())[1], 32.0F);
}
