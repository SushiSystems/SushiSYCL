/**************************************************************************/
/* group_reductions.hpp                                                   */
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
 * @file group_reductions.hpp
 * @brief Declares the reductions and scans of a group.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/group_algorithms/is_group.hpp>
#include <SushiSYCL/group_algorithms/known_identity.hpp>
#include <SushiSYCL/work_groups/group_algorithms.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says whether a group @p Group can combine values with @p Operator.
    template <typename Group, typename Operator>
    inline constexpr bool can_combine_v = sycl::is_group_v<Group> && is_function_object_v<Operator>;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns the values of @p group combined with @p combine.
        /// @tparam BinaryOperation A function object of SYCL such as `plus<>`, here and below.
        template <typename Group, typename T, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] T reduce_over_group(Group /*group*/, T value, BinaryOperation combine)
        {
            return SushiSYCL::reduce(SushiSYCL::Api::GroupKindOf<Group>(), value, combine);
        }

        /// @brief Returns @p first combined with the values of @p group.
        template <typename Group, typename V, typename T, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] T reduce_over_group(Group group, V value, T first, BinaryOperation combine)
        {
            return static_cast<T>(
                combine(first, reduce_over_group(group, static_cast<T>(value), combine)));
        }

        /// @brief Returns the values up to that of the calling work-item, combined in order.
        template <typename Group, typename T, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] T inclusive_scan_over_group(Group /*group*/, T value, BinaryOperation combine)
        {
            return SushiSYCL::inclusive_scan(SushiSYCL::Api::GroupKindOf<Group>(), value, combine);
        }

        /// @brief Returns @p first combined with the values up to that of the calling work-item.
        template <typename Group, typename V, typename BinaryOperation, typename T,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] T inclusive_scan_over_group(Group group, V value, BinaryOperation combine,
                                                  T first)
        {
            return static_cast<T>(
                combine(first, inclusive_scan_over_group(group, static_cast<T>(value), combine)));
        }

        /// @brief Returns @p first combined with the values before that of the calling work-item.
        template <typename Group, typename V, typename T, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] T exclusive_scan_over_group(Group /*group*/, V value, T first,
                                                  BinaryOperation combine)
        {
            return SushiSYCL::exclusive_scan(SushiSYCL::Api::GroupKindOf<Group>(),
                                             static_cast<T>(value), first, combine);
        }

        /// @brief Returns the values before that of the calling work-item, combined in order; the
        /// first one gets the identity of @p combine.
        template <typename Group, typename T, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] T exclusive_scan_over_group(Group group, T value, BinaryOperation combine)
        {
            static_assert(has_known_identity_v<BinaryOperation, T>,
                          "An exclusive scan without a first value needs an operator whose "
                          "identity is known.");
            return exclusive_scan_over_group(group, value, known_identity_v<BinaryOperation, T>,
                                             combine);
        }
    } // namespace sushisycl_v0
} // namespace sycl
