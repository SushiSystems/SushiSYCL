/**************************************************************************/
/* test_library_math.cpp                                                  */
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
 * @file test_library_math.cpp
 * @brief Tests that kernels call the math functions of the standard library.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/sycl.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <vector>

#include "language_mode.hpp"
#include "shared_vector.hpp"

/// @brief Calls @p call with each function whose result a device may round, and its operands.
#define SY_ROUNDED_CALLS(call)                                                                     \
    call(std::acos, x)                                                                             \
    call(std::acosh, y)                                                                            \
    call(std::asin, x)                                                                             \
    call(std::asinh, x)                                                                            \
    call(std::atan, x)                                                                             \
    call(std::atan2, x, y)                                                                         \
    call(std::atanh, x)                                                                            \
    call(std::cbrt, y)                                                                             \
    call(std::cos, x)                                                                              \
    call(std::cosh, x)                                                                             \
    call(std::erf, x)                                                                              \
    call(std::erfc, x)                                                                             \
    call(std::exp, x)                                                                              \
    call(std::exp2, x)                                                                             \
    call(std::expm1, x)                                                                            \
    call(std::hypot, x, y)                                                                         \
    call(std::hypot, x, y, -y)                                                                     \
    call(std::lgamma, y)                                                                           \
    call(std::log, y)                                                                              \
    call(std::log10, y)                                                                            \
    call(std::log1p, x)                                                                            \
    call(std::log2, y)                                                                             \
    call(std::pow, x, y)                                                                           \
    call(std::pow, y, 3)                                                                           \
    call(std::sin, x)                                                                              \
    call(std::sinh, x)                                                                             \
    call(std::sqrt, y)                                                                             \
    call(std::tan, x)                                                                              \
    call(std::tanh, x)                                                                             \
    call(std::tgamma, y)                                                                           \
    call(built_in_sine, x)

/// @brief Calls @p call with each function whose result has one right value, and its operands.
#define SY_EXACT_CALLS(call)                                                                       \
    call(std::ceil, y)                                                                             \
    call(std::copysign, x, -y)                                                                     \
    call(std::fabs, -y)                                                                            \
    call(std::fdim, y, x)                                                                          \
    call(std::fdim, x, y)                                                                          \
    call(std::floor, -y)                                                                           \
    call(std::fma, x, y, x)                                                                        \
    call(std::fmax, x, y)                                                                          \
    call(std::fmin, x, y)                                                                          \
    call(std::fmod, y, x)                                                                          \
    call(std::ilogb, x)                                                                            \
    call(std::ldexp, x, 3)                                                                         \
    call(std::llrint, y)                                                                           \
    call(std::llround, -y)                                                                         \
    call(std::logb, x)                                                                             \
    call(std::lrint, y)                                                                            \
    call(std::lround, -y)                                                                          \
    call(std::nearbyint, y)                                                                        \
    call(std::nextafter, x, y)                                                                     \
    call(std::nextafter, x, -y)                                                                    \
    call(std::remainder, y, x)                                                                     \
    call(std::rint, y)                                                                             \
    call(std::round, y)                                                                            \
    call(std::scalbln, x, -3L)                                                                     \
    call(std::scalbn, x, -3)                                                                       \
    call(std::signbit, -x)                                                                         \
    call(std::trunc, -y)

namespace
{
    /// @brief Returns the sine as the library of GCC asks clang for it.
    float built_in_sine(float x)
    {
        return __builtin_sinf(x);
    }

    /// @brief Returns the sine as the library of GCC asks clang for it.
    double built_in_sine(double x)
    {
        return __builtin_sin(x);
    }

    /// @brief Holds a call and what the host's library returns for it.
    template <typename Number>
    struct HostResult
    {
            const char* call;
            Number value;
    };

/// @brief Computes one call in a kernel.
#define SY_IN_KERNEL(function, ...) *next++ = static_cast<Number>(function(__VA_ARGS__));
/// @brief Names one call and computes it on the host.
#define SY_ON_HOST(function, ...)                                                                  \
    {#function "(" #__VA_ARGS__ ")", static_cast<Number>(function(__VA_ARGS__))},

    /// @brief Writes the result of each call from @p result on.
    template <typename Number>
    struct CallsTheLibrary
    {
            Number* result;
            const Number* operands;

            void operator()() const
            {
                Number* next = result;
                const Number x = operands[0];
                const Number y = operands[1];
                SY_ROUNDED_CALLS(SY_IN_KERNEL)
                SY_EXACT_CALLS(SY_IN_KERNEL)
            }
    };

    /// @brief Writes both results of the functions that give two from @p result on.
    template <typename Number>
    struct CallsForTwoResults
    {
            Number* result;
            const Number* operands;

            void operator()() const
            {
                int exponent = 0;
                int quotient = 0;
                Number whole = 0;
                result[0] = std::frexp(operands[0], &exponent);
                result[2] = std::modf(operands[1], &whole);
                result[4] = std::remquo(operands[1], operands[0], &quotient);
                result[1] = static_cast<Number>(exponent);
                result[3] = whole;
                // The library promises the last three bits of the quotient.
                result[5] = static_cast<Number>(quotient & 7);
            }
    };

    /// @brief Returns the @p count numbers a @p Kernel writes for two operands, none without them.
    template <typename Kernel, typename Number>
    std::vector<Number> results_of(std::size_t count, Number x, Number y)
    {
        sycl::queue queue;
        if (sizeof(Number) == sizeof(double) && !queue.get_device().has(sycl::aspect::fp64))
        {
            return {};
        }
        SharedVector<Number> results = shared_vector(queue, count, Number(0));
        SharedVector<Number> operands = shared_vector(queue, 2, x);
        operands[1] = y;
        queue.single_task(Kernel{results.data(), operands.data()}).wait();
        return on_host(results);
    }

    /// @brief Compares the calls for @p Number; OpenCL allows none of them more than 16 units in the
    /// last place.
    template <typename Number>
    void expect_the_results_of_the_host()
    {
        const Number x = Number(0.625);
        const Number y = Number(1.75);
        const HostResult<Number> rounded[] = {SY_ROUNDED_CALLS(SY_ON_HOST)};
        const HostResult<Number> exact[] = {SY_EXACT_CALLS(SY_ON_HOST)};
        const std::vector<Number> results = results_of<CallsTheLibrary<Number>>(
            std::size(rounded) + std::size(exact), x, y);
        if (results.empty())
        {
            GTEST_SKIP() << "the device has no double";
        }

        const Number bound = 16 * std::numeric_limits<Number>::epsilon();
        const Number* result = results.data();
        for (const HostResult<Number>& expected : rounded)
        {
            EXPECT_NEAR(*result++, expected.value, bound * std::fabs(expected.value))
                << expected.call;
        }
        for (const HostResult<Number>& expected : exact)
        {
            EXPECT_EQ(*result++, expected.value) << expected.call;
        }
    }

    /// @brief Checks both results of the functions that give two, for @p Number.
    template <typename Number>
    void expect_both_results()
    {
        const std::vector<Number> results =
            results_of<CallsForTwoResults<Number>>(6, Number(10), Number(-24.75));
        if (results.empty())
        {
            GTEST_SKIP() << "the device has no double";
        }

        // 10 is 0.625 * 2^4, and -24.75 is -2 * 10 - 4.75.
        EXPECT_EQ(results, (std::vector<Number>{Number(0.625), 4, Number(-0.75), -24,
                                                Number(-4.75), -2 & 7}));
    }

#undef SY_IN_KERNEL
#undef SY_ON_HOST
} // namespace

TEST(Medium_SyclLibraryMath, SY_IN_MODE(ReturnsTheResultsOfTheHostForFloat))
{
    expect_the_results_of_the_host<float>();
}

TEST(Medium_SyclLibraryMath, SY_IN_MODE(ReturnsTheResultsOfTheHostForDouble))
{
    expect_the_results_of_the_host<double>();
}

TEST(Medium_SyclLibraryMath, SY_IN_MODE(WritesBothResultsForFloat))
{
    expect_both_results<float>();
}

TEST(Medium_SyclLibraryMath, SY_IN_MODE(WritesBothResultsForDouble))
{
    expect_both_results<double>();
}
