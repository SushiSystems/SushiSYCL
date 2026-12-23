/**************************************************************************/
/* id.hpp                                                                 */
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
 * @file id.hpp
 * @brief Declares the place of a work-item in an index space.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/index_space/index_vector.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/launch_shapes/single_index.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        template <int Dimensions, bool WithOffset>
        class item;

        /// @brief Holds the index of each dimension.
        template <int Dimensions = 1>
        class id : public SushiSYCL::Api::IndexVector<
                       id<Dimensions>, Dimensions,
                       SushiSYCL::SingleIndex<id<Dimensions>, Dimensions, std::size_t>>
        {
                using Base = SushiSYCL::Api::IndexVector<
                    id<Dimensions>, Dimensions,
                    SushiSYCL::SingleIndex<id<Dimensions>, Dimensions, std::size_t>>;

            public:
                static constexpr int dimensions = Dimensions;

                /// @brief Holds 0 in each dimension.
                constexpr id() noexcept : Base(0)
                {
                }

                /// @brief Holds the index of one dimension.
                template <int Count = Dimensions, std::enable_if_t<Count == 1, int> = 0>
                constexpr id(std::size_t first) noexcept : Base(first)
                {
                }

                /// @brief Holds the indices of two dimensions, the slower one first.
                template <int Count = Dimensions, std::enable_if_t<Count == 2, int> = 0>
                constexpr id(std::size_t first, std::size_t second) noexcept : Base(first, second)
                {
                }

                /// @brief Holds the indices of three dimensions, the slowest one first.
                template <int Count = Dimensions, std::enable_if_t<Count == 3, int> = 0>
                constexpr id(std::size_t first, std::size_t second, std::size_t third) noexcept
                    : Base(first, second, third)
                {
                }

                /// @brief Holds the counts of @p counts.
                constexpr id(const range<Dimensions>& counts) noexcept : Base(0)
                {
                    for (int dimension = 0; dimension < Dimensions; ++dimension)
                    {
                        (*this)[dimension] = counts[dimension];
                    }
                }

                /// @brief Holds the place of @p item.
                template <bool WithOffset>
                constexpr id(const item<Dimensions, WithOffset>& item) noexcept : id(item.get_id())
                {
                }

                /// @brief Returns whether the index of the one dimension is @p right.
                template <typename Integer, int Count = Dimensions,
                          std::enable_if_t<Count == 1 && std::is_integral_v<Integer>, int> = 0>
                friend constexpr bool operator==(const id& left, Integer right) noexcept
                {
                    return left[0] == static_cast<std::size_t>(right);
                }

                /// @brief Returns whether the index of the one dimension is another than @p right.
                template <typename Integer, int Count = Dimensions,
                          std::enable_if_t<Count == 1 && std::is_integral_v<Integer>, int> = 0>
                friend constexpr bool operator!=(const id& left, Integer right) noexcept
                {
                    return left[0] != static_cast<std::size_t>(right);
                }

                /// @brief Returns whether the index of the one dimension is @p left.
                template <typename Integer, int Count = Dimensions,
                          std::enable_if_t<Count == 1 && std::is_integral_v<Integer>, int> = 0>
                friend constexpr bool operator==(Integer left, const id& right) noexcept
                {
                    return static_cast<std::size_t>(left) == right[0];
                }

                /// @brief Returns whether the index of the one dimension is another than @p left.
                template <typename Integer, int Count = Dimensions,
                          std::enable_if_t<Count == 1 && std::is_integral_v<Integer>, int> = 0>
                friend constexpr bool operator!=(Integer left, const id& right) noexcept
                {
                    return static_cast<std::size_t>(left) != right[0];
                }
        };

        id(std::size_t) -> id<1>;
        id(std::size_t, std::size_t) -> id<2>;
        id(std::size_t, std::size_t, std::size_t) -> id<3>;
    } // namespace sushisycl_v0
} // namespace sycl
