/**************************************************************************/
/* test_library_complex.cpp                                               */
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
 * @file test_library_complex.cpp
 * @brief Tests that kernels compute with the complex numbers of the standard library.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/sycl.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <cstddef>
#include <iterator>
#include <limits>
#include <vector>

#include "language_mode.hpp"
#include "shared_vector.hpp"

/// @brief Calls @p call with each expression of two complex numbers.
#define SY_COMPLEX_CALLS(call)                                                                     \
    call(x + y)                                                                                    \
    call(x * y)                                                                                    \
    call(x / y)                                                                                    \
    call(built_in_product(x, y))                                                                   \
    call(built_in_quotient(x, y))                                                                  \
    call(std::conj(x))                                                                             \
    call(std::abs(x))                                                                              \
    call(std::arg(x))                                                                              \
    call(std::norm(x))                                                                             \
    call(std::exp(x))                                                                              \
    call(std::log(x))                                                                              \
    call(std::pow(x, y))                                                                           \
    call(std::sqrt(x))                                                                             \
    call(std::cos(x))                                                                              \
    call(std::sin(x))                                                                              \
    call(std::cosh(x))                                                                             \
    call(std::sinh(x))                                                                             \
    call(std::tanh(x))                                                                             \
    call(std::tan(x))                                                                              \
    call(std::acos(x))                                                                             \
    call(std::asin(x))                                                                             \
    call(std::atan(x))                                                                             \
    call(std::acosh(x))                                                                            \
    call(std::asinh(x))                                                                            \
    call(std::atanh(x))                                                                            \
    call(std::proj(x))                                                                             \
    call(std::log10(x))                                                                            \
    call(std::polar(y.real(), x.real()))                                                           \
    call(std::pow(x, y.real()))                                                                    \
    call(std::pow(y.real(), x))                                                                    \
    call(x / y.real())

namespace
{
#if defined(__SYCL_DEVICE_ONLY__)
#pragma clang diagnostic push
// The library of GCC computes with the complex type of C, which C++ has as an extension of clang.
#pragma clang diagnostic ignored "-Wc99-extensions"
    /// @brief Multiplies as the library of GCC asks clang for it.
    template <typename Number>
    std::complex<Number> built_in_product(const std::complex<Number>& x,
                                          const std::complex<Number>& y)
    {
        const auto product =
            __builtin_complex(x.real(), x.imag()) * __builtin_complex(y.real(), y.imag());
        return {__real__(product), __imag__(product)};
    }

    /// @brief Divides as the library of GCC asks clang for it.
    template <typename Number>
    std::complex<Number> built_in_quotient(const std::complex<Number>& x,
                                           const std::complex<Number>& y)
    {
        const auto quotient =
            __builtin_complex(x.real(), x.imag()) / __builtin_complex(y.real(), y.imag());
        return {__real__(quotient), __imag__(quotient)};
    }
#pragma clang diagnostic pop
#else
    /// @brief Multiplies as the library does; Windows has no function for the product of clang.
    template <typename Number>
    std::complex<Number> built_in_product(const std::complex<Number>& x,
                                          const std::complex<Number>& y)
    {
        return x * y;
    }

    /// @brief Divides as the library does; Windows has no function for the quotient of clang.
    template <typename Number>
    std::complex<Number> built_in_quotient(const std::complex<Number>& x,
                                           const std::complex<Number>& y)
    {
        return x / y;
    }
#endif

/// @brief Computes one expression in a kernel.
#define SY_IN_KERNEL(...) *next++ = __VA_ARGS__;
/// @brief Names one expression and computes it on the host.
#define SY_ON_HOST(...) {#__VA_ARGS__, __VA_ARGS__},

    /// @brief Holds an expression and its value on the host.
    template <typename Number>
    struct HostResult
    {
            const char* expression;
            std::complex<Number> value;
    };

    /// @brief Writes the value of each expression from @p result on.
    template <typename Number>
    struct ComputesWithComplexNumbers
    {
            std::complex<Number>* result;
            const std::complex<Number>* operands;

            void operator()() const
            {
                std::complex<Number>* next = result;
                const std::complex<Number> x = operands[0];
                const std::complex<Number> y = operands[1];
                SY_COMPLEX_CALLS(SY_IN_KERNEL)
            }
    };

    /// @brief Compares the expressions for @p Number, with 16 units in the last place of the
    /// magnitude for each part.
    template <typename Number>
    void expect_the_results_of_the_host()
    {
        sycl::queue queue;
        if (sizeof(Number) == sizeof(double) && !queue.get_device().has(sycl::aspect::fp64))
        {
            GTEST_SKIP() << "the device has no double";
        }
        const std::complex<Number> x{Number(0.625), Number(-1.5)};
        const std::complex<Number> y{Number(1.75), Number(0.25)};
        const HostResult<Number> expected[] = {SY_COMPLEX_CALLS(SY_ON_HOST)};
        SharedVector<std::complex<Number>> results =
            shared_vector(queue, std::size(expected), std::complex<Number>{});
        SharedVector<std::complex<Number>> operands = shared_vector(queue, 2, x);
        operands[1] = y;
        queue.single_task(ComputesWithComplexNumbers<Number>{results.data(), operands.data()})
            .wait();

        for (std::size_t index = 0; index < std::size(expected); ++index)
        {
            const std::complex<Number> value = expected[index].value;
            const Number bound =
                16 * std::numeric_limits<Number>::epsilon() * (std::abs(value) + Number(1));
            EXPECT_NEAR(results[index].real(), value.real(), bound) << expected[index].expression;
            EXPECT_NEAR(results[index].imag(), value.imag(), bound) << expected[index].expression;
        }
    }

#undef SY_IN_KERNEL
#undef SY_ON_HOST
} // namespace

TEST(Medium_SyclLibraryComplex, SY_IN_MODE(ReturnsTheResultsOfTheHostForFloat))
{
    expect_the_results_of_the_host<float>();
}

TEST(Medium_SyclLibraryComplex, SY_IN_MODE(ReturnsTheResultsOfTheHostForDouble))
{
    expect_the_results_of_the_host<double>();
}

TEST(Medium_SyclLibraryComplex, SY_IN_MODE(AnInfiniteOperandGivesAnInfiniteResult))
{
    const float infinity = std::numeric_limits<float>::infinity();
    sycl::queue queue;
    if (!queue.get_device().is_gpu())
    {
        GTEST_SKIP() << "the host computes with the functions of its own library";
    }
    SharedVector<std::complex<float>> numbers = shared_vector(
        queue, 2, std::complex<float>{infinity, std::numeric_limits<float>::quiet_NaN()});
    queue
        .single_task(
            [number = numbers.data()]
            {
                const std::complex<float> finite{1.0F, 1.0F};
                number[0] = built_in_product(number[0], finite);
                number[1] = built_in_quotient(number[1], finite);
            })
        .wait();
    EXPECT_TRUE(std::isinf(numbers[0].real()) || std::isinf(numbers[0].imag())) << numbers[0];
    EXPECT_TRUE(std::isinf(numbers[1].real()) || std::isinf(numbers[1].imag())) << numbers[1];
}

TEST(Medium_SyclLibraryComplex, SY_IN_MODE(TheMagnitudeOfAnInfiniteNumberIsInfinite))
{
    sycl::queue queue;
    SharedVector<std::complex<float>> number =
        shared_vector(queue, 1, std::complex<float>{std::numeric_limits<float>::infinity(), 1.0F});
    SharedVector<float> magnitude = shared_vector(queue, 1, 0.0F);
    queue
        .single_task([result = magnitude.data(), operand = number.data()]
                     { *result = std::abs(*operand); })
        .wait();
    EXPECT_EQ(magnitude[0], std::numeric_limits<float>::infinity());
}
