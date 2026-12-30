/**************************************************************************/
/* test_complex_functions.cpp                                             */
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
 * @file test_complex_functions.cpp
 * @brief Tests that a kernel computes the functions of complex numbers as the host's library does.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/sycl.hpp>

#include <gtest/gtest.h>

#include <complex>
#include <cstddef>
#include <iterator>
#include <limits>

#include <SushiSYCL/device_math/complex_elementary_functions.hpp>
#include <SushiSYCL/device_math/complex_functions.hpp>
#include <SushiSYCL/device_math/complex_inverse_functions.hpp>
#include <SushiSYCL/device_math/complex_power_functions.hpp>

#include "language_mode.hpp"
#include "shared_vector.hpp"

/// @brief Calls @p call with each function of one complex number and its name in the library.
#define SY_COMPLEX_FUNCTIONS(call)                                                                 \
    call(ComplexAcos, acos)                                                                        \
    call(ComplexAcosh, acosh)                                                                      \
    call(ComplexAsin, asin)                                                                        \
    call(ComplexAsinh, asinh)                                                                      \
    call(ComplexAtan, atan)                                                                        \
    call(ComplexAtanh, atanh)                                                                      \
    call(ComplexConj, conj)                                                                        \
    call(ComplexCos, cos)                                                                          \
    call(ComplexCosh, cosh)                                                                        \
    call(ComplexExp, exp)                                                                          \
    call(ComplexLog, log)                                                                          \
    call(ComplexProj, proj)                                                                        \
    call(ComplexSin, sin)                                                                          \
    call(ComplexSinh, sinh)                                                                        \
    call(ComplexSqrt, sqrt)                                                                        \
    call(ComplexTan, tan)                                                                          \
    call(ComplexTanh, tanh)

namespace
{
    namespace DeviceMath = SushiSYCL::DeviceMath;

/// @brief Computes one function in a kernel.
#define SY_IN_KERNEL(Function, name) *next++ = DeviceMath::Function{}(z);
/// @brief Names one function and computes it with the host's library.
#define SY_ON_HOST(Function, name) {#name, std::name(z)},

    /// @brief Holds the name of a function and its value on the host.
    struct NamedValue
    {
            const char* name;
            std::complex<double> value;
    };

    /// @brief Writes the value of each function from @p result on.
    template <typename Number>
    struct ComputesEveryComplexFunction
    {
            DeviceMath::ComplexParts<Number>* result;
            const DeviceMath::ComplexParts<Number>* operand;

            void operator()() const
            {
                DeviceMath::ComplexParts<Number>* next = result;
                const DeviceMath::ComplexParts<Number> z = *operand;
                SY_COMPLEX_FUNCTIONS(SY_IN_KERNEL)
            }
    };

    /// @brief Compares the functions at @p z, with 16 units in the last place of the magnitude for
    /// each part.
    template <typename Number>
    void expect_the_functions_of_the_host(const std::complex<double>& z)
    {
        using Parts = DeviceMath::ComplexParts<Number>;
        sycl::queue queue;
        if (sizeof(Number) == sizeof(double) && !queue.get_device().has(sycl::aspect::fp64))
        {
            GTEST_SKIP() << "the device has no double";
        }
        const NamedValue expected[] = {SY_COMPLEX_FUNCTIONS(SY_ON_HOST)};
        SharedVector<Parts> results = shared_vector(queue, std::size(expected), Parts{});
        SharedVector<Parts> operand = shared_vector(
            queue, 1, Parts{static_cast<Number>(z.real()), static_cast<Number>(z.imag())});
        queue.single_task(ComputesEveryComplexFunction<Number>{results.data(), operand.data()})
            .wait();

        for (std::size_t index = 0; index < std::size(expected); ++index)
        {
            const std::complex<double> value = expected[index].value;
            const double bound = 16 * std::numeric_limits<Number>::epsilon() * std::abs(value);
            EXPECT_NEAR(results[index].real, value.real(), bound) << expected[index].name;
            EXPECT_NEAR(results[index].imaginary, value.imag(), bound) << expected[index].name;
        }
    }

#undef SY_IN_KERNEL
#undef SY_ON_HOST
} // namespace

TEST(Medium_SyclComplexFunctions, SY_IN_MODE(AgreeWithTheHostForFloat))
{
    expect_the_functions_of_the_host<float>({0.625, -1.5});
    expect_the_functions_of_the_host<float>({-2.5, 0.75});
}

TEST(Medium_SyclComplexFunctions, SY_IN_MODE(AgreeWithTheHostForDouble))
{
    expect_the_functions_of_the_host<double>({0.625, -1.5});
    expect_the_functions_of_the_host<double>({-2.5, 0.75});
}

TEST(Medium_SyclComplexFunctions, SY_IN_MODE(APowerAgreesWithTheHost))
{
    using Parts = DeviceMath::ComplexParts<float>;
    sycl::queue queue;
    SharedVector<Parts> numbers = shared_vector(queue, 2, Parts{0.625F, -1.5F});
    numbers[1] = Parts{1.75F, 0.25F};
    queue
        .single_task([number = numbers.data()]
                     { number[0] = DeviceMath::ComplexPow{}(number[0], number[1]); })
        .wait();
    const std::complex<double> expected =
        std::pow(std::complex<double>(0.625, -1.5), std::complex<double>(1.75, 0.25));
    const double bound = 16 * std::numeric_limits<float>::epsilon() * std::abs(expected);
    EXPECT_NEAR(numbers[0].real, expected.real(), bound);
    EXPECT_NEAR(numbers[0].imaginary, expected.imag(), bound);
}
