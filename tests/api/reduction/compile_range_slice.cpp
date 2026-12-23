/**************************************************************************/
/* compile_range_slice.cpp                                                */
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
 * @file compile_range_slice.cpp
 * @brief Checks that the work-items of a reduction visit each place once.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/range_slice.hpp>

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/index_space/linear_index.hpp>

using SushiSYCL::Api::RangeSlice;

namespace RangeSliceChecks
{
    /// @brief Returns whether the work-items of @p groups groups of @p Stride visit each place of
    /// @p extent once, each in ascending order.
    template <std::uint64_t Stride, int Dimensions>
    constexpr bool visits_each_place_once(const sycl::range<Dimensions>& extent,
                                          std::uint64_t groups)
    {
        int visits[128] = {};
        bool is_ascending = true;
        for (std::uint64_t place = 0; place < groups * Stride; ++place)
        {
            std::size_t next = 0;
            RangeSlice<Dimensions, Stride>(extent, groups, place / Stride, place % Stride)
                .visit(
                    [&](const sycl::id<Dimensions>& index)
                    {
                        const std::size_t linear = SushiSYCL::Api::linear_index(index, extent);
                        is_ascending = is_ascending && linear >= next;
                        next = linear + 1;
                        ++visits[linear];
                    });
        }
        for (std::size_t linear = 0; linear < 128; ++linear)
        {
            is_ascending = is_ascending && visits[linear] == (linear < extent.size() ? 1 : 0);
        }
        return is_ascending;
    }

    /// @brief Returns which places one work-item visits, as the bits of a number.
    constexpr std::uint64_t bits_of(const RangeSlice<1, 4>& slice)
    {
        std::uint64_t bits = 0;
        slice.visit(
            [&bits](const sycl::id<1>& index)
            {
                bits |= std::uint64_t{1} << index[0];
            });
        return bits;
    }
} // namespace RangeSliceChecks

using RangeSliceChecks::visits_each_place_once;

static_assert(visits_each_place_once<1>(sycl::range<1>(100), 7));
static_assert(visits_each_place_once<1>(sycl::range<2>(9, 11), 5));
static_assert(visits_each_place_once<1>(sycl::range<3>(3, 5, 7), 105));
static_assert(visits_each_place_once<16>(sycl::range<1>(100), 3));
static_assert(visits_each_place_once<16>(sycl::range<2>(33, 3), 2));
static_assert(visits_each_place_once<16>(sycl::range<3>(5, 5, 3), 2));
static_assert(visits_each_place_once<16>(sycl::range<2>(2, 60), 3));
static_assert(visits_each_place_once<4>(sycl::range<2>(0, 5), 1));
static_assert(RangeSliceChecks::bits_of(RangeSlice<1, 4>(sycl::range<1>(20), 2, 1, 2)) ==
              ((1U << 12) | (1U << 16)));
