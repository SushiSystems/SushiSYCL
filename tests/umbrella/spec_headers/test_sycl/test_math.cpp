/**************************************************************************/
/* test_math.cpp                                                          */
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
 * @file test_math.cpp
 * @brief Tests that the math functions return on a device what the host's library returns.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/sycl.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <limits>

#include "language_mode.hpp"
#include "shared_vector.hpp"

/// @brief Calls @p call with each function, what it returns for x = 0.625 and y = 1.75, and its
/// operands.
#define SY_MATH_CALLS(call)                                                                        \
    call(acos, std::acos(x), x)                                                                    \
    call(acosh, std::acosh(y), y)                                                                  \
    call(asin, std::asin(x), x)                                                                    \
    call(asinh, std::asinh(x), x)                                                                  \
    call(atan, std::atan(x), x)                                                                    \
    call(atan2, std::atan2(x, y), x, y)                                                            \
    call(atanh, std::atanh(x), x)                                                                  \
    call(cbrt, std::cbrt(y), y)                                                                    \
    call(ceil, 2.0, y)                                                                             \
    call(copysign, -x, x, -y)                                                                      \
    call(cos, std::cos(x), x)                                                                      \
    call(cosh, std::cosh(x), x)                                                                    \
    call(cospi, std::cos(K_PI * x), x)                                                             \
    call(erf, std::erf(x), x)                                                                      \
    call(erfc, std::erfc(x), x)                                                                    \
    call(exp, std::exp(x), x)                                                                      \
    call(exp10, std::pow(10.0, x), x)                                                              \
    call(exp2, std::exp2(x), x)                                                                    \
    call(expm1, std::expm1(x), x)                                                                  \
    call(fabs, y, -y)                                                                              \
    call(floor, 1.0, y)                                                                            \
    call(fma, 1.71875, x, y, x)                                                                    \
    call(fmax, y, x, y)                                                                            \
    call(fmin, x, x, y)                                                                            \
    call(fmod, 0.5, y, x)                                                                          \
    call(hypot, std::hypot(x, y), x, y)                                                            \
    call(ldexp, 5.0, x, 3)                                                                         \
    call(lgamma, std::lgamma(y), y)                                                                \
    call(log, std::log(y), y)                                                                      \
    call(log10, std::log10(y), y)                                                                  \
    call(log1p, std::log1p(x), x)                                                                  \
    call(log2, std::log2(y), y)                                                                    \
    call(pow, std::pow(x, y), x, y)                                                                \
    call(pown, 0.244140625, x, 3)                                                                  \
    call(remainder, -0.125, y, x)                                                                  \
    call(rint, 2.0, y)                                                                             \
    call(round, 2.0, y)                                                                            \
    call(rsqrt, 1.0 / std::sqrt(y), y)                                                             \
    call(sin, std::sin(x), x)                                                                      \
    call(sinh, std::sinh(x), x)                                                                    \
    call(sinpi, std::sin(K_PI * x), x)                                                             \
    call(sqrt, std::sqrt(y), y)                                                                    \
    call(tan, std::tan(x), x)                                                                      \
    call(tanh, std::tanh(x), x)                                                                    \
    call(tgamma, std::tgamma(y), y)                                                                \
    call(trunc, 1.0, y)

namespace
{
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Holds the name of a function and its result by the host's library.
    struct HostResult
    {
            const char* name;
            double value;
    };

/// @brief Computes one function in a kernel.
#define SY_IN_KERNEL(name, expected, ...) *result++ = sycl::name(__VA_ARGS__);
/// @brief Names one function and its result.
#define SY_ON_HOST(name, expected, ...) {#name, expected},

    /// @brief Writes the result of each function from @p result on.
    template <typename Number>
    struct CallsEveryFunction
    {
            Number* result;
            const Number* operands;

            void operator()() const
            {
                Number* result = this->result;
                const Number x = operands[0];
                const Number y = operands[1];
                SY_MATH_CALLS(SY_IN_KERNEL)
                *result = sycl::sincos(
                    x, sycl::address_space_cast<sycl::access::address_space::global_space,
                                                sycl::access::decorated::no>(result + 1));
            }
    };

    /// @brief Compares the functions for @p Number; OpenCL allows none of them more than 16 units
    /// in the last place.
    template <typename Number>
    void expect_the_results_of_the_host()
    {
        const double x = 0.625;
        const double y = 1.75;
        const HostResult expected[] = {
            SY_MATH_CALLS(SY_ON_HOST){"sincos", std::sin(x)}, {"sincos", std::cos(x)}};
        sycl::queue queue;
        if (sizeof(Number) == sizeof(double) && !queue.get_device().has(sycl::aspect::fp64))
        {
            GTEST_SKIP() << "the device has no double";
        }
        SharedVector<Number> results = shared_vector(queue, std::size(expected), Number(0));
        SharedVector<Number> operands = shared_vector(queue, 2, static_cast<Number>(x));
        operands[1] = static_cast<Number>(y);
        queue.single_task(CallsEveryFunction<Number>{results.data(), operands.data()}).wait();
        for (std::size_t each = 0; each < std::size(expected); ++each)
        {
            const double bound = 16 * std::numeric_limits<Number>::epsilon();
            EXPECT_NEAR(results[each], expected[each].value,
                        bound * std::fabs(expected[each].value))
                << expected[each].name;
        }
    }

#undef SY_IN_KERNEL
#undef SY_ON_HOST
} // namespace

TEST(Medium_SyclMath, SY_IN_MODE(ReturnsTheResultsOfTheHostForFloat))
{
    expect_the_results_of_the_host<float>();
}

TEST(Medium_SyclMath, SY_IN_MODE(ReturnsTheResultsOfTheHostForDouble))
{
    expect_the_results_of_the_host<double>();
}
