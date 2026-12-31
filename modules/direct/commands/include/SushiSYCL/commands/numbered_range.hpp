/**************************************************************************/
/* numbered_range.hpp                                                     */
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
 * @file numbered_range.hpp
 * @brief Counts the work-items of a plain range and finds the indices of a numbered one.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/narrow_divisor.hpp>
#include <SushiSYCL/commands/work_size.hpp>

namespace SushiSYCL
{
    /**
     * @brief Numbers the work-items of a range, those of the last dimension first.
     *
     * The host builds it with the divisors a work-item needs.
     * @tparam Dimensions 1, 2 or 3.
     */
    template <int Dimensions>
    class NumberedRange final
    {
            static_assert(Dimensions >= 1 && Dimensions <= 3, "A range has 1, 2 or 3 dimensions.");

        public:
            /// @brief Spans the last @p Dimensions counts of @p size.
            explicit constexpr NumberedRange(const WorkSize& size) noexcept
                : is_narrow_(size.item_count() < NarrowDivisor::K_LIMIT ? 1 : 0),
                  item_count_(size.item_count())
            {
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    counts_[dimension] = size.counts[3 - Dimensions + dimension];
                }
                for (int dimension = 1; dimension < Dimensions; ++dimension)
                {
                    divisors_[dimension - 1] = NarrowDivisor(counts_[dimension]);
                }
            }

            /// @brief Returns the number of work-items per dimension.
            [[nodiscard]] constexpr WorkSize size() const noexcept
            {
                WorkSize size;
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    size.counts[3 - Dimensions + dimension] = counts_[dimension];
                }
                return size;
            }

            /// @brief Returns how many work-items there are.
            [[nodiscard]] constexpr std::uint64_t item_count() const noexcept
            {
                return item_count_;
            }

            /// @brief Returns the indices of the work-item numbered @p item.
            /// @pre item < item_count()
            [[nodiscard]] constexpr ItemIndices indices_of(std::uint64_t item) const noexcept
            {
                const Division line = divide(item, Dimensions - 1);
                if constexpr (Dimensions == 3)
                {
                    const Division slice = divide(line.quotient, 1);
                    return {slice.quotient, slice.remainder, line.remainder};
                }
                else
                {
                    return {0, line.quotient, line.remainder};
                }
            }

        private:
            /// @brief Holds the result of a division.
            struct Division
            {
                    std::uint64_t quotient;
                    std::uint64_t remainder;
            };

            /// @brief Divides @p number by the count of @p dimension, which is not the first one.
            [[nodiscard]] constexpr Division divide(std::uint64_t number,
                                                    int dimension) const noexcept
            {
                const std::uint64_t count = counts_[dimension];
                if (is_narrow_ != 0)
                {
                    const auto narrow = static_cast<std::uint32_t>(number);
                    const std::uint32_t quotient = divisors_[dimension - 1].quotient(narrow);
                    return {quotient, narrow - quotient * static_cast<std::uint32_t>(count)};
                }
                const std::uint64_t quotient = number / count;
                return {quotient, number - quotient * count};
            }

            std::uint64_t counts_[Dimensions] = {};
            NarrowDivisor divisors_[Dimensions - 1];
            std::uint32_t is_narrow_; /**< Is 1 when 32 bits hold every number, else 0. */
            std::uint64_t item_count_;
    };

    /// @brief Is the case of one dimension, where the number of a work-item is its index.
    template <>
    class NumberedRange<1> final
    {
        public:
            /// @brief Spans the last count of @p size.
            explicit constexpr NumberedRange(const WorkSize& size) noexcept
                : item_count_(size.counts[2])
            {
            }

            /// @brief Returns the number of work-items per dimension.
            [[nodiscard]] constexpr WorkSize size() const noexcept
            {
                return {{1, 1, item_count_}};
            }

            /// @brief Returns how many work-items there are.
            [[nodiscard]] constexpr std::uint64_t item_count() const noexcept
            {
                return item_count_;
            }

            /// @brief Returns the indices of the work-item numbered @p item.
            /// @pre item < item_count()
            [[nodiscard]] constexpr ItemIndices indices_of(std::uint64_t item) const noexcept
            {
                return {0, 0, item};
            }

        private:
            std::uint64_t item_count_;
    };
} // namespace SushiSYCL
