/**************************************************************************/
/* compile_joint_slice.cpp                                                */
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
 * @file compile_joint_slice.cpp
 * @brief Checks how a group shares out an array.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/joint_slice.hpp>

#include <cstddef>
#include <cstdint>

namespace JointSliceChecks
{
    /// @brief Returns whether the slices of @p items cover @p count elements in order.
    constexpr bool are_consecutive(std::size_t count, std::uint64_t items)
    {
        std::size_t next = 0;
        for (std::uint64_t item = 0; item < items; ++item)
        {
            const SushiSYCL::Api::JointSlice slice =
                SushiSYCL::Api::joint_slice(count, item, items);
            const std::size_t size = slice.end - slice.begin;
            if (slice.begin != next || size < count / items || size > count / items + 1)
            {
                return false;
            }
            next = slice.end;
        }
        return next == count;
    }
} // namespace JointSliceChecks

static_assert(JointSliceChecks::are_consecutive(0, 7));
static_assert(JointSliceChecks::are_consecutive(3, 7));
static_assert(JointSliceChecks::are_consecutive(28, 7));
static_assert(JointSliceChecks::are_consecutive(100, 7));
static_assert(JointSliceChecks::are_consecutive(5, 1));
