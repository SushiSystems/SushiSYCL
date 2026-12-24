/**************************************************************************/
/* nvptx_matrix.hpp                                                       */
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
 * @file nvptx_matrix.hpp
 * @brief Declares the products of matrix fragments an NVIDIA GPU computes per warp.
 * @author Mustafa Garip
 * @see modules/device/target_nvptx/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/matrix_order.hpp>

namespace SushiSYCL::TargetNvptx
{
    /// @brief Multiplies fragments of 16 rows and 16 columns with the `wmma` instructions of PTX.
    /// @pre Every work-item of a full sub-group makes the same call.
    struct NvptxMatrix
    {
            /// @brief Counts the rows and the columns of every fragment.
            static constexpr std::size_t K_FRAGMENT_EDGE = 16;

            /// @brief Holds a work-item's registers of a factor of 16-bit numbers.
            struct HalfFragment
            {
                    std::int32_t words[8]; /**< Holds two numbers each. */
            };

            /// @brief Holds a work-item's registers of a sum.
            struct SumFragment
            {
                    float values[8]; /**< Holds the numbers. */
            };

            /// @brief Loads a left factor; @p stride counts the numbers from one line to the next.
            template <MatrixOrder Order>
            static void load_first_factor(HalfFragment& factor, const void* source,
                                          std::uint32_t stride) noexcept
            {
                __hmma_m16n16k16_ld_a(factor.words, static_cast<const int*>(source), stride,
                                      Order == MatrixOrder::ColumnMajor);
            }

            /// @brief Loads a right factor; @p stride counts the numbers from one line to the next.
            template <MatrixOrder Order>
            static void load_second_factor(HalfFragment& factor, const void* source,
                                           std::uint32_t stride) noexcept
            {
                __hmma_m16n16k16_ld_b(factor.words, static_cast<const int*>(source), stride,
                                      Order == MatrixOrder::ColumnMajor);
            }

            /// @brief Gives every element of @p factor the bits @p bits.
            static void fill_factor(HalfFragment& factor, std::uint16_t bits) noexcept
            {
                const std::uint32_t pair = std::uint32_t{bits} << 16U | bits;
                for (std::int32_t& word : factor.words)
                {
                    word = static_cast<std::int32_t>(pair);
                }
            }

            /// @brief Loads a sum; @p stride counts the numbers from one line to the next.
            template <MatrixOrder Order>
            static void load_sum(SumFragment& sum, const float* source,
                                 std::uint32_t stride) noexcept
            {
                __hmma_m16n16k16_ld_c_f32(sum.values, source, stride,
                                          Order == MatrixOrder::ColumnMajor);
            }

            /// @brief Stores a sum; @p stride counts the numbers from one line to the next.
            template <MatrixOrder Order>
            static void store_sum(const SumFragment& sum, float* destination,
                                  std::uint32_t stride) noexcept
            {
                __hmma_m16n16k16_st_c_f32(destination, sum.values, stride,
                                          Order == MatrixOrder::ColumnMajor);
            }

            /// @brief Gives every element of @p sum the value @p value.
            static void fill_sum(SumFragment& sum, float value) noexcept
            {
                for (float& element : sum.values)
                {
                    element = value;
                }
            }

            /// @brief Sets @p result to @p addend plus the product of @p first and @p second.
            /// @tparam FirstOrder The order in which @p first was loaded.
            /// @tparam SecondOrder The order in which @p second was loaded.
            template <MatrixOrder FirstOrder, MatrixOrder SecondOrder>
            static void add_product(SumFragment& result, const HalfFragment& first,
                                    const HalfFragment& second, const SumFragment& addend) noexcept
            {
                __hmma_m16n16k16_mma_f32f32(result.values, first.words, second.words, addend.values,
                                            (FirstOrder == MatrixOrder::ColumnMajor ? 2 : 0) +
                                                (SecondOrder == MatrixOrder::ColumnMajor ? 1 : 0),
                                            0);
            }
    };
} // namespace SushiSYCL::TargetNvptx
