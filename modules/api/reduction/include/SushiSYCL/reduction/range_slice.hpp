/**************************************************************************/
/* range_slice.hpp                                                        */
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
 * @file range_slice.hpp
 * @brief Declares the part of a range one work-item of a reduction visits.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Visits the places of a range that belong to one work-item.
     *
     * The groups take consecutive parts of the range, whose sizes differ by one at most, and the
     * work-items of a group take turns: each visits every @p Stride th place of the part.
     * @tparam Stride The number of work-items of a group.
     */
    template <int Dimensions, std::uint64_t Stride>
    class RangeSlice final
    {
        public:
            /// @brief Is the part of the work-item @p item of the group @p group, one of @p groups.
            constexpr RangeSlice(const sycl::range<Dimensions>& extent, std::uint64_t groups,
                                 std::uint64_t group, std::uint64_t item) noexcept
                : extent_(extent)
            {
                const std::uint64_t size = extent.size() / groups;
                const std::uint64_t longer = extent.size() % groups;
                const std::uint64_t count = size + (group < longer ? 1 : 0);
                first_ = group * size + (group < longer ? group : longer) + item;
                count_ = item < count ? (count - item - 1) / Stride + 1 : 0;
            }

            /// @brief Calls @p visit with the `sycl::id` of each place, row by row.
            template <typename Visit>
            constexpr void visit(const Visit& visit) const
            {
                if (count_ == 0)
                {
                    return;
                }
                sycl::id<Dimensions> place;
                place[K_LAST] = static_cast<std::size_t>(first_);
                carry(place);
                for (std::uint64_t left = count_; left != 0; carry(place))
                {
                    const std::uint64_t room = (extent_[K_LAST] - place[K_LAST] - 1) / Stride + 1;
                    const std::uint64_t visits = left < room ? left : room;
                    sycl::id<Dimensions> current = place;
                    for (std::uint64_t turn = 0; turn < visits; ++turn)
                    {
                        current[K_LAST] = place[K_LAST] + static_cast<std::size_t>(turn * Stride);
                        visit(current);
                    }
                    place[K_LAST] += static_cast<std::size_t>(visits * Stride);
                    left -= visits;
                }
            }

        private:
            static constexpr int K_LAST = Dimensions - 1;

            /// @brief Moves what goes past the end of a row to the rows behind it.
            constexpr void carry(sycl::id<Dimensions>& place) const noexcept
            {
                for (int dimension = K_LAST;
                     dimension > 0 && place[dimension] >= extent_[dimension]; --dimension)
                {
                    place[dimension - 1] += place[dimension] / extent_[dimension];
                    place[dimension] %= extent_[dimension];
                }
            }

            sycl::range<Dimensions> extent_;
            std::uint64_t first_ = 0;
            std::uint64_t count_ = 0;
    };
} // namespace SushiSYCL::Api
