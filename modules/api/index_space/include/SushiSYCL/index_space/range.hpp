/**************************************************************************/
/* range.hpp                                                              */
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
 * @file range.hpp
 * @brief Declares the size of an index space.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/index_space/index_vector.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Counts the work-items of each dimension.
        template <int Dimensions = 1>
        class range : public SushiSYCL::Api::IndexVector<range<Dimensions>, Dimensions,
                                                         SushiSYCL::Api::NoConversion>
        {
                using Base = SushiSYCL::Api::IndexVector<range<Dimensions>, Dimensions,
                                                         SushiSYCL::Api::NoConversion>;

            public:
                static constexpr int dimensions = Dimensions;

                /// @brief Counts @p first work-items in one dimension.
                template <int Count = Dimensions, std::enable_if_t<Count == 1, int> = 0>
                constexpr range(std::size_t first) noexcept : Base(first)
                {
                }

                /// @brief Counts work-items in two dimensions, the slower one first.
                template <int Count = Dimensions, std::enable_if_t<Count == 2, int> = 0>
                constexpr range(std::size_t first, std::size_t second) noexcept
                    : Base(first, second)
                {
                }

                /// @brief Counts work-items in three dimensions, the slowest one first.
                template <int Count = Dimensions, std::enable_if_t<Count == 3, int> = 0>
                constexpr range(std::size_t first, std::size_t second, std::size_t third) noexcept
                    : Base(first, second, third)
                {
                }

                /// @brief Returns the number of work-items.
                [[nodiscard]] constexpr std::size_t size() const noexcept
                {
                    std::size_t product = 1;
                    for (int dimension = 0; dimension < Dimensions; ++dimension)
                    {
                        product *= (*this)[dimension];
                    }
                    return product;
                }
        };

        range(std::size_t) -> range<1>;
        range(std::size_t, std::size_t) -> range<2>;
        range(std::size_t, std::size_t, std::size_t) -> range<3>;
    } // namespace sushisycl_v0
} // namespace sycl
