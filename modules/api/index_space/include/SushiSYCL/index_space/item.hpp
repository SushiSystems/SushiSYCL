/**************************************************************************/
/* item.hpp                                                               */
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
 * @file item.hpp
 * @brief Declares what a kernel over a range receives.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/launch_shapes/single_index.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Holds the place of a work-item and the range it is in.
        /// @tparam WithOffset Says whether `get_offset` exists; no launch gives an offset.
        template <int Dimensions = 1, bool WithOffset = true>
        class item
            : public SushiSYCL::SingleIndex<item<Dimensions, WithOffset>, Dimensions, std::size_t>
        {
            public:
                static constexpr int dimensions = Dimensions;

                /// @brief Is the item at @p place of @p extent; the launch makes the items.
                constexpr item(const range<Dimensions>& extent,
                               const id<Dimensions>& place) noexcept
                    : extent_(extent), place_(place)
                {
                }

                /// @brief Is @p other, with `get_offset`.
                template <bool Other, std::enable_if_t<WithOffset && !Other, int> = 0>
                constexpr item(const item<Dimensions, Other>& other) noexcept
                    : item(other.get_range(), other.get_id())
                {
                }

                /// @brief Returns the place of the item.
                [[nodiscard]] constexpr id<Dimensions> get_id() const noexcept
                {
                    return place_;
                }

                /// @brief Returns the index of the item in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_id(int dimension) const noexcept
                {
                    return place_[dimension];
                }

                /// @brief Returns the index of the item in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t operator[](int dimension) const noexcept
                {
                    return place_[dimension];
                }

                /// @brief Returns the range the item is in.
                [[nodiscard]] constexpr range<Dimensions> get_range() const noexcept
                {
                    return extent_;
                }

                /// @brief Returns the size of the range in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_range(int dimension) const noexcept
                {
                    return extent_[dimension];
                }

                /// @brief Returns 0 in each dimension.
                template <bool Offset = WithOffset, std::enable_if_t<Offset, int> = 0>
                [[nodiscard]] constexpr id<Dimensions> get_offset() const noexcept
                {
                    return {};
                }

                /// @brief Returns the number of items before this one, the last dimension fastest.
                [[nodiscard]] constexpr std::size_t get_linear_id() const noexcept
                {
                    std::size_t linear = place_[0];
                    for (int dimension = 1; dimension < Dimensions; ++dimension)
                    {
                        linear = linear * extent_[dimension] + place_[dimension];
                    }
                    return linear;
                }

                friend constexpr bool operator==(const item& left, const item& right) noexcept
                {
                    return left.extent_ == right.extent_ && left.place_ == right.place_;
                }

                friend constexpr bool operator!=(const item& left, const item& right) noexcept
                {
                    return !(left == right);
                }

            private:
                range<Dimensions> extent_;
                id<Dimensions> place_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
