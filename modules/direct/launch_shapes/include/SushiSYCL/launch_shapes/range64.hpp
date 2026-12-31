/**************************************************************************/
/* range64.hpp                                                            */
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
 * @file range64.hpp
 * @brief Declares the shape of a launch without work-groups, of any size.
 * @author Mustafa Garip
 * @see modules/direct/launch_shapes/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/call_kernel.hpp>
#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/numbered_range.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/launch_shapes/index64.hpp>

namespace SushiSYCL
{
    /// @brief Runs a kernel once for each `Index64` of a range.
    /// @tparam Dimensions 1, 2 or 3, taken from the number of sizes.
    template <int Dimensions>
    class Range64 final
    {
        public:
            /// @brief Spans @p sizes work-items, the slowest dimension first.
            template <typename... Sizes,
                      std::enable_if_t<sizeof...(Sizes) == Dimensions &&
                                           (std::is_convertible_v<Sizes, std::uint64_t> && ...),
                                       int> = 0>
            explicit constexpr Range64(Sizes... sizes) noexcept : range_(work_size_of(sizes...))
            {
            }

            /// @brief Returns the number of work-items per dimension.
            [[nodiscard]] constexpr WorkSize global_size() const noexcept
            {
                return range_.size();
            }

            /// @brief Returns zeros, which let the backend choose the groups.
            [[nodiscard]] constexpr WorkSize local_size() const noexcept
            {
                return WorkSize{{0, 0, 0}};
            }

            /// @brief Returns how many work-items there are.
            [[nodiscard]] constexpr std::uint64_t item_count() const noexcept
            {
                return range_.item_count();
            }

            /// @brief Returns the indices of the work-item numbered @p item.
            /// @pre item < item_count()
            [[nodiscard]] constexpr ItemIndices indices_of(std::uint64_t item) const noexcept
            {
                return range_.indices_of(item);
            }

            /// @brief Calls @p kernel for the item at the three indices.
            template <typename Kernel>
            [[gnu::always_inline]] constexpr auto run_item(const Kernel& kernel,
                                                           std::uint64_t slice, std::uint64_t row,
                                                           std::uint64_t column) const
                -> std::void_t<decltype(kernel(Index64<Dimensions>(slice, row, column)))>
            {
                call_kernel(kernel, Index64<Dimensions>(slice, row, column));
            }

        private:
            /// @brief Returns @p sizes as the counts of the last dimensions.
            template <typename... Sizes>
            [[nodiscard]] static constexpr WorkSize work_size_of(Sizes... sizes) noexcept
            {
                WorkSize size;
                int dimension = 3 - Dimensions;
                ((size.counts[dimension++] = static_cast<std::uint64_t>(sizes)), ...);
                return size;
            }

            NumberedRange<Dimensions> range_;
    };

    template <typename... Sizes>
    Range64(Sizes...) -> Range64<static_cast<int>(sizeof...(Sizes))>;
} // namespace SushiSYCL
