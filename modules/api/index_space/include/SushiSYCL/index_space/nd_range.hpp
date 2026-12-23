/**************************************************************************/
/* nd_range.hpp                                                           */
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
 * @file nd_range.hpp
 * @brief Declares the size of an index space with work-groups.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <SushiSYCL/index_space/range.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Holds how many work-items a launch has and how many each work-group has.
        template <int Dimensions = 1>
        class nd_range
        {
            public:
                static constexpr int dimensions = Dimensions;

                /// @brief Splits @p global work-items into groups of @p local; the launch checks that
                /// they divide evenly.
                constexpr nd_range(const range<Dimensions>& global,
                                   const range<Dimensions>& local) noexcept
                    : global_(global), local_(local)
                {
                }

                /// @brief Returns the number of work-items.
                [[nodiscard]] constexpr range<Dimensions> get_global_range() const noexcept
                {
                    return global_;
                }

                /// @brief Returns the number of work-items of a group.
                [[nodiscard]] constexpr range<Dimensions> get_local_range() const noexcept
                {
                    return local_;
                }

                /// @brief Returns the number of groups.
                [[nodiscard]] constexpr range<Dimensions> get_group_range() const noexcept
                {
                    return global_ / local_;
                }

                friend constexpr bool operator==(const nd_range& left,
                                                 const nd_range& right) noexcept
                {
                    return left.global_ == right.global_ && left.local_ == right.local_;
                }

                friend constexpr bool operator!=(const nd_range& left,
                                                 const nd_range& right) noexcept
                {
                    return !(left == right);
                }

            private:
                range<Dimensions> global_;
                range<Dimensions> local_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
