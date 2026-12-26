/**************************************************************************/
/* is_target_intrinsics.hpp                                               */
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
 * @file is_target_intrinsics.hpp
 * @brief Declares what a device target supplies to the code of a kernel.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/has_math.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

namespace SushiSYCL
{
    /// @brief Combines two values for the checks below.
    struct ContractCombine
    {
            /// @brief Returns the combination of @p left and @p right.
            int operator()(int left, int right) const noexcept;
    };

    /// @brief Is true for a type that says where a work-item stands in its sub-group.
    template <typename Target, typename = void>
    inline constexpr bool has_sub_group_place_v = false;

    /// @brief Asks for five counts of 32 bits.
    template <typename Target>
    inline constexpr bool has_sub_group_place_v<
        Target,
        std::void_t<decltype(Target::sub_group_id()), decltype(Target::sub_group_count()),
                    decltype(Target::sub_group_local_id()), decltype(Target::sub_group_size()),
                    decltype(Target::sub_group_max_size())>> =
        std::is_same_v<decltype(Target::sub_group_id()), std::uint32_t> &&
        std::is_same_v<decltype(Target::sub_group_count()), std::uint32_t> &&
        std::is_same_v<decltype(Target::sub_group_local_id()), std::uint32_t> &&
        std::is_same_v<decltype(Target::sub_group_size()), std::uint32_t> &&
        std::is_same_v<decltype(Target::sub_group_max_size()), std::uint32_t>;

    /// @brief Is true for a type that says how large the groups are that serve a plain range.
    template <typename Target, typename = void>
    inline constexpr bool has_range_groups_v = false;

    /// @brief Asks for a count of 32 bits, which the backend of the target reports too.
    template <typename Target>
    inline constexpr bool
        has_range_groups_v<Target, std::void_t<decltype(Target::K_RANGE_GROUP_SIZE)>> =
            std::is_same_v<decltype(Target::K_RANGE_GROUP_SIZE), const std::uint32_t>;

    /// @brief Is true for a type that lets the work-items of a group wait for each other.
    template <typename Target, typename = void>
    inline constexpr bool has_synchronisation_v = false;

    /// @brief Asks for a barrier and a fence.
    template <typename Target>
    inline constexpr bool has_synchronisation_v<
        Target, std::void_t<decltype(Target::barrier(GroupScope{}, MemoryScope{})),
                            decltype(Target::fence(MemoryOrder{}, MemoryScope{}))>> = true;

    /// @brief Is true for a type that exchanges and combines the values of a group.
    template <typename Target, typename = void>
    inline constexpr bool has_group_algorithms_v = false;

    /// @brief Asks for a selection, a reduction, a vote and the two scans, each over either scope.
    template <typename Target>
    inline constexpr bool has_group_algorithms_v<
        Target,
        std::void_t<decltype(Target::select(GroupScope{}, 0, std::uint64_t{})),
                    decltype(Target::reduce(GroupScope{}, 0, ContractCombine{})),
                    decltype(Target::any(GroupScope{}, true)),
                    decltype(Target::inclusive_scan(GroupScope{}, 0, ContractCombine{})),
                    decltype(Target::exclusive_scan(GroupScope{}, 0, 0, ContractCombine{}))>> =
        std::is_same_v<decltype(Target::select(GroupScope{}, 0, std::uint64_t{})), int> &&
        std::is_same_v<decltype(Target::reduce(GroupScope{}, 0, ContractCombine{})), int> &&
        std::is_same_v<decltype(Target::any(GroupScope{}, true)), bool> &&
        std::is_same_v<decltype(Target::inclusive_scan(GroupScope{}, 0, ContractCombine{})), int> &&
        std::is_same_v<decltype(Target::exclusive_scan(GroupScope{}, 0, 0, ContractCombine{})),
                       int>;

    /// @brief Is true for a type that gives a group memory of its own.
    template <typename Target, typename = void>
    inline constexpr bool has_local_memory_v = false;

    /// @brief Asks for the memory the launch sizes and for memory a kernel sizes.
    template <typename Target>
    inline constexpr bool
        has_local_memory_v<Target, std::void_t<decltype(Target::dynamic_local_base()),
                                               decltype(Target::template static_local<4, 4>())>> =
            std::is_same_v<decltype(Target::dynamic_local_base()), void*> &&
            std::is_same_v<decltype(Target::template static_local<4, 4>()), void*>;

    /// @brief Is true for a type whose operations on one object no other work-item can split.
    template <typename Target, typename = void>
    inline constexpr bool has_atomics_v = false;

    /// @brief Asks for each operation on an integer; it returns the value the object had.
    template <typename Target>
    inline constexpr bool has_atomics_v<
        Target,
        std::void_t<decltype(Target::atomic_load(static_cast<const int*>(nullptr), AtomicAccess{})),
                    decltype(Target::atomic_store(static_cast<int*>(nullptr), 0, AtomicAccess{})),
                    decltype(Target::atomic_exchange(static_cast<int*>(nullptr), 0,
                                                     AtomicAccess{})),
                    decltype(Target::atomic_compare_exchange(static_cast<int*>(nullptr),
                                                             *static_cast<int*>(nullptr), 0,
                                                             AtomicAccess{}, MemoryOrder{})),
                    decltype(Target::atomic_add(static_cast<int*>(nullptr), 0, AtomicAccess{})),
                    decltype(Target::atomic_min(static_cast<int*>(nullptr), 0, AtomicAccess{})),
                    decltype(Target::atomic_max(static_cast<int*>(nullptr), 0, AtomicAccess{})),
                    decltype(Target::atomic_and(static_cast<int*>(nullptr), 0, AtomicAccess{})),
                    decltype(Target::atomic_or(static_cast<int*>(nullptr), 0, AtomicAccess{})),
                    decltype(Target::atomic_xor(static_cast<int*>(nullptr), 0, AtomicAccess{}))>> =
        std::is_same_v<
            decltype(Target::atomic_load(static_cast<const int*>(nullptr), AtomicAccess{})), int> &&
        std::is_same_v<decltype(Target::atomic_add(static_cast<int*>(nullptr), 0, AtomicAccess{})),
                       int>;

    /// @brief Is true for a type that ends a kernel asking for what the device lacks.
    template <typename Target, typename = void>
    inline constexpr bool has_refusal_v = false;

    /// @brief Asks for `refuse(operation)`, which gets the name of the operation and never returns.
    template <typename Target>
    inline constexpr bool has_refusal_v<Target, std::void_t<decltype(Target::refuse(""))>> = true;

    /// @brief Says whether @p Target supplies all the code of a kernel asks of its device.
    template <typename Target>
    inline constexpr bool is_target_intrinsics_v =
        has_sub_group_place_v<Target> && has_range_groups_v<Target> &&
        has_synchronisation_v<Target> && has_group_algorithms_v<Target> &&
        has_local_memory_v<Target> && has_atomics_v<Target> && has_math_v<Target> &&
        has_refusal_v<Target>;
} // namespace SushiSYCL
