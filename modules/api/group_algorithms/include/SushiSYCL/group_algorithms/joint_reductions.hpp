/**************************************************************************/
/* joint_reductions.hpp                                                   */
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
 * @file joint_reductions.hpp
 * @brief Declares the reductions and scans of an array by a group.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/group_algorithms/group_barrier.hpp>
#include <SushiSYCL/group_algorithms/group_reductions.hpp>
#include <SushiSYCL/group_algorithms/joint_slice.hpp>
#include <SushiSYCL/group_algorithms/known_identity.hpp>

namespace SushiSYCL::Api
{
    /// @brief Is the type of the elements @p Pointer points to.
    template <typename Pointer>
    using ElementOf = std::decay_t<decltype(*static_cast<Pointer*>(nullptr)[0])>;

    /// @brief Returns the elements of @p slice of @p first combined with @p combine.
    /// @tparam Total The type of the result.
    template <typename Total, typename Pointer, typename Combine>
    [[nodiscard]] Total reduce_slice(Pointer first, JointSlice slice, Combine combine)
    {
        static_assert(sycl::has_known_identity_v<Combine, Total>,
                      "A joint algorithm needs an operator whose identity is known.");
        Total total = sycl::known_identity_v<Combine, Total>;
        for (std::size_t element = slice.begin; element < slice.end; ++element)
        {
            total = static_cast<Total>(combine(total, static_cast<Total>(first[element])));
        }
        return total;
    }

    /**
     * @brief Writes what the elements before each one, and @p start, combine to.
     *
     * @tparam IncludesElement Says whether the element itself belongs to its result.
     * @return The address behind the last result.
     */
    template <bool IncludesElement, typename Group, typename In, typename Out, typename Total,
              typename Combine>
    Out scan_jointly(Group group, In first, In last, Out result, Total start, Combine combine)
    {
        const auto count = static_cast<std::size_t>(last - first);
        const JointSlice slice = joint_slice_of(group, count);
        Total before = sycl::exclusive_scan_over_group(
            group, reduce_slice<Total>(first, slice, combine), start, combine);
        for (std::size_t element = slice.begin; element < slice.end; ++element)
        {
            const Total with =
                static_cast<Total>(combine(before, static_cast<Total>(first[element])));
            result[element] = IncludesElement ? with : before;
            before = with;
        }
        sycl::group_barrier(group);
        return result + (last - first);
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns @p first_value combined with the elements from @p first up to @p last.
        /// @pre Every work-item of @p group calls this with the same arguments, here and below.
        template <typename Group, typename Ptr, typename T, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] T joint_reduce(Group group, Ptr first, Ptr last, T first_value,
                                     BinaryOperation combine)
        {
            const SushiSYCL::Api::JointSlice slice =
                SushiSYCL::Api::joint_slice_of(group, static_cast<std::size_t>(last - first));
            return reduce_over_group(group, SushiSYCL::Api::reduce_slice<T>(first, slice, combine),
                                     first_value, combine);
        }

        /// @brief Returns the elements from @p first up to @p last combined, or the identity of
        /// @p combine when there is none.
        template <typename Group, typename Ptr, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        [[nodiscard]] SushiSYCL::Api::ElementOf<Ptr> joint_reduce(Group group, Ptr first, Ptr last,
                                                                  BinaryOperation combine)
        {
            using Total = SushiSYCL::Api::ElementOf<Ptr>;
            return joint_reduce(group, first, last, known_identity_v<BinaryOperation, Total>,
                                combine);
        }

        /// @brief Writes to @p result what @p first_value and the elements before each one combine
        /// to; @p result may be @p first, here and below.
        /// @return The address behind the last result, here and below.
        template <typename Group, typename InPtr, typename OutPtr, typename T,
                  typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        OutPtr joint_exclusive_scan(Group group, InPtr first, InPtr last, OutPtr result,
                                    T first_value, BinaryOperation combine)
        {
            return SushiSYCL::Api::scan_jointly<false>(group, first, last, result, first_value,
                                                       combine);
        }

        /// @brief Writes to @p result what the elements before each one combine to.
        template <typename Group, typename InPtr, typename OutPtr, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        OutPtr joint_exclusive_scan(Group group, InPtr first, InPtr last, OutPtr result,
                                    BinaryOperation combine)
        {
            using Total = SushiSYCL::Api::ElementOf<InPtr>;
            return joint_exclusive_scan(group, first, last, result,
                                        known_identity_v<BinaryOperation, Total>, combine);
        }

        /// @brief Writes to @p result what @p first_value and the elements up to each one combine to.
        template <typename Group, typename InPtr, typename OutPtr, typename BinaryOperation,
                  typename T,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        OutPtr joint_inclusive_scan(Group group, InPtr first, InPtr last, OutPtr result,
                                    BinaryOperation combine, T first_value)
        {
            return SushiSYCL::Api::scan_jointly<true>(group, first, last, result, first_value,
                                                      combine);
        }

        /// @brief Writes to @p result what the elements up to each one combine to.
        template <typename Group, typename InPtr, typename OutPtr, typename BinaryOperation,
                  std::enable_if_t<SushiSYCL::Api::can_combine_v<Group, BinaryOperation>, int> = 0>
        OutPtr joint_inclusive_scan(Group group, InPtr first, InPtr last, OutPtr result,
                                    BinaryOperation combine)
        {
            using Total = SushiSYCL::Api::ElementOf<InPtr>;
            return joint_inclusive_scan(group, first, last, result, combine,
                                        known_identity_v<BinaryOperation, Total>);
        }
    } // namespace sushisycl_v0
} // namespace sycl
