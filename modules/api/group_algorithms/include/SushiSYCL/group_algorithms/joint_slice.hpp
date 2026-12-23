/**************************************************************************/
/* joint_slice.hpp                                                        */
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
 * @file joint_slice.hpp
 * @brief Declares how a group shares out the elements of an array.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace SushiSYCL::Api
{
    /// @brief Holds the elements one work-item of a group works on.
    struct JointSlice
    {
            std::size_t begin; /**< Is the first one. */
            std::size_t end;   /**< Is the one behind the last. */
    };

    /**
     * @brief Returns the elements the work-item @p item of @p items takes out of @p count.
     *
     * The slices follow each other in the order of the work-items and differ by one element at most.
     */
    [[nodiscard]] constexpr JointSlice joint_slice(std::size_t count, std::uint64_t item,
                                                   std::uint64_t items) noexcept
    {
        const std::size_t least = count / items;
        const std::size_t longer = count % items;
        const std::size_t begin = item * least + (item < longer ? item : longer);
        return {begin, begin + least + (item < longer ? 1 : 0)};
    }

    /// @brief Returns the elements the calling work-item of @p group takes out of @p count.
    template <typename Group>
    [[nodiscard]] constexpr JointSlice joint_slice_of(const Group& group,
                                                      std::size_t count) noexcept
    {
        return joint_slice(count, group.get_local_linear_id(), group.get_local_linear_range());
    }
} // namespace SushiSYCL::Api
