/**************************************************************************/
/* array_target.hpp                                                       */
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
 * @file array_target.hpp
 * @brief Declares a host target that multiplies 2 by 2 fragments, and one without matrix units.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>

#include <SushiSYCL/target_contract/matrix_order.hpp>
#include <SushiSYCL/vector_types/bit_cast.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace MatrixChecks
{
    using SushiSYCL::MatrixOrder;

    /// @brief Keeps every fragment by rows and does the work of a matrix unit in loops.
    struct ArrayTarget
    {
            static constexpr std::size_t K_FRAGMENT_EDGE = 2;

            using HalfFragment = std::array<sycl::half, 4>;
            using SumFragment = std::array<float, 4>;

            /// @brief Returns the place of element (@p row, @p column) in lines @p stride apart.
            template <MatrixOrder Order>
            static std::size_t place_of(std::size_t row, std::size_t column, std::uint32_t stride)
            {
                return Order == MatrixOrder::RowMajor ? row * stride + column
                                                      : column * stride + row;
            }

            /// @brief Reads @p fragment from lines @p stride apart.
            template <MatrixOrder Order, typename Fragment>
            static void load(Fragment& fragment, const void* source, std::uint32_t stride)
            {
                const auto* const elements =
                    static_cast<const typename Fragment::value_type*>(source);
                for (std::size_t element = 0; element < 4; ++element)
                {
                    fragment[element] = elements[place_of<Order>(element / 2, element % 2, stride)];
                }
            }

            template <MatrixOrder Order>
            static void load_first_factor(HalfFragment& factor, const void* source,
                                          std::uint32_t stride)
            {
                load<Order>(factor, source, stride);
            }

            template <MatrixOrder Order>
            static void load_second_factor(HalfFragment& factor, const void* source,
                                           std::uint32_t stride)
            {
                load<Order>(factor, source, stride);
            }

            static void fill_factor(HalfFragment& factor, std::uint16_t bits)
            {
                factor.fill(sycl::bit_cast<sycl::half>(bits));
            }

            template <MatrixOrder Order>
            static void load_sum(SumFragment& sum, const float* source, std::uint32_t stride)
            {
                load<Order>(sum, source, stride);
            }

            template <MatrixOrder Order>
            static void store_sum(const SumFragment& sum, float* destination, std::uint32_t stride)
            {
                for (std::size_t element = 0; element < 4; ++element)
                {
                    destination[place_of<Order>(element / 2, element % 2, stride)] = sum[element];
                }
            }

            static void fill_sum(SumFragment& sum, float value)
            {
                sum.fill(value);
            }

            template <MatrixOrder FirstOrder, MatrixOrder SecondOrder>
            static void add_product(SumFragment& result, const HalfFragment& first,
                                    const HalfFragment& second, const SumFragment& addend)
            {
                SumFragment sum = addend;
                for (std::size_t element = 0; element < 8; ++element)
                {
                    const std::size_t row = element / 4;
                    const std::size_t column = element / 2 % 2;
                    const std::size_t depth = element % 2;
                    sum[row * 2 + column] += static_cast<float>(first[row * 2 + depth]) *
                                             static_cast<float>(second[depth * 2 + column]);
                }
                result = sum;
            }

            /// @brief Throws the name of the operation, which a test reads.
            [[noreturn]] static void refuse(const char* operation)
            {
                throw std::runtime_error(operation);
            }
    };

    /// @brief Is a target without matrix units.
    struct PlainTarget
    {
            /// @brief Throws the name of the operation, which a test reads.
            [[noreturn]] static void refuse(const char* operation)
            {
                throw std::runtime_error(operation);
            }
    };
} // namespace MatrixChecks
