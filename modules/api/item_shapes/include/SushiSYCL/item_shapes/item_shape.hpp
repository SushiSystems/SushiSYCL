/**************************************************************************/
/* item_shape.hpp                                                         */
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
 * @file item_shape.hpp
 * @brief Declares the shape of a launch over a `sycl::range`.
 * @author Mustafa Garip
 * @see modules/api/item_shapes/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/call_kernel.hpp>
#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/numbered_range.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/item.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/item_shapes/range_of.hpp>
#include <SushiSYCL/item_shapes/work_size_of.hpp>

namespace SushiSYCL::Api
{
    /// @brief Calls a kernel with the `sycl::item` of each place of a range.
    template <int Dimensions>
    class ItemShape final
    {
        public:
            /// @brief Spans @p extent.
            explicit constexpr ItemShape(const sycl::range<Dimensions>& extent) noexcept
                : range_(work_size_of(extent))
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

            /// @brief Calls @p kernel with the item at the three indices.
            template <typename Kernel>
            [[gnu::always_inline]] constexpr auto run_item(const Kernel& kernel,
                                                           std::uint64_t slice, std::uint64_t row,
                                                           std::uint64_t column) const
                -> std::void_t<decltype(kernel(declared_value<sycl::item<Dimensions, false>>()))>
            {
                const std::uint64_t indices[3] = {slice, row, column};
                sycl::id<Dimensions> place;
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    place[dimension] =
                        static_cast<std::size_t>(indices[3 - Dimensions + dimension]);
                }
                call_kernel(kernel, sycl::item<Dimensions, false>(
                                        range_of<Dimensions>(range_.size()), place));
            }

        private:
            NumberedRange<Dimensions> range_;
    };
} // namespace SushiSYCL::Api
