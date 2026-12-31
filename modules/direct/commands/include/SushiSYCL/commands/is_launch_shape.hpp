/**************************************************************************/
/* is_launch_shape.hpp                                                    */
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
 * @file is_launch_shape.hpp
 * @brief Declares the contract of the index space of a launch.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL
{
    /// @brief Says whether @p Candidate holds the sizes of a launch as bytes that can be copied.
    template <typename Candidate, typename = void>
    inline constexpr bool has_launch_sizes_v = false;

    /// @brief Asks for `global_size()` and `local_size()`, both a `WorkSize`.
    template <typename Candidate>
    inline constexpr bool has_launch_sizes_v<
        Candidate, std::void_t<decltype(declared_value<const Candidate&>().global_size()),
                               decltype(declared_value<const Candidate&>().local_size())>> =
        std::is_same_v<decltype(declared_value<const Candidate&>().global_size()), WorkSize> &&
        std::is_same_v<decltype(declared_value<const Candidate&>().local_size()), WorkSize> &&
        std::is_trivially_copyable_v<Candidate>;

    /// @brief Says whether @p Candidate finds the indices of a numbered work-item.
    template <typename Candidate, typename = void>
    inline constexpr bool numbers_items_v = false;

    /// @brief Asks for `item_count()` and `indices_of(item)`.
    template <typename Candidate>
    inline constexpr bool numbers_items_v<
        Candidate,
        std::void_t<decltype(declared_value<const Candidate&>().item_count()),
                    decltype(declared_value<const Candidate&>().indices_of(std::uint64_t{}))>> =
        std::is_same_v<decltype(declared_value<const Candidate&>().item_count()), std::uint64_t> &&
        std::is_same_v<decltype(declared_value<const Candidate&>().indices_of(std::uint64_t{})),
                       ItemIndices>;

    /// @brief Says whether @p Candidate counts its work-groups.
    template <typename Candidate, typename = void>
    inline constexpr bool counts_groups_v = false;

    /// @brief Asks for `group_counts()`, a `WorkSize` of groups.
    template <typename Candidate>
    inline constexpr bool counts_groups_v<
        Candidate, std::void_t<decltype(declared_value<const Candidate&>().group_counts())>> =
        std::is_same_v<decltype(declared_value<const Candidate&>().group_counts()), WorkSize>;

    /// @brief Says whether @p Candidate calls @p Kernel for an item without a work-group.
    template <typename Candidate, typename Kernel, typename = void>
    inline constexpr bool runs_range_items_v = false;

    /// @brief Asks for `run_item(kernel, slice, row, column)`.
    template <typename Candidate, typename Kernel>
    inline constexpr bool runs_range_items_v<
        Candidate, Kernel,
        std::void_t<decltype(declared_value<const Candidate&>().run_item(
            declared_value<const Kernel&>(), std::uint64_t{}, std::uint64_t{}, std::uint64_t{}))>> =
        true;

    /// @brief Says whether @p Candidate calls @p Kernel for a work-item of a work-group.
    template <typename Candidate, typename Kernel, typename = void>
    inline constexpr bool runs_group_items_v = false;

    /// @brief Asks for `run_item(kernel, place)` with a `WorkItemPlace`.
    template <typename Candidate, typename Kernel>
    inline constexpr bool runs_group_items_v<
        Candidate, Kernel,
        std::void_t<decltype(declared_value<const Candidate&>().run_item(
            declared_value<const Kernel&>(), declared_value<const WorkItemPlace&>()))>> = true;

    /**
     * @brief Says whether @p Candidate is the index space of a launch of @p Kernel.
     *
     * It sizes the launch and calls the kernel for one of its items, either without a work-group,
     * where it numbers the items, or with one, where it counts the groups.
     */
    template <typename Candidate, typename Kernel>
    inline constexpr bool is_launch_shape_v =
        has_launch_sizes_v<Candidate> &&
        (runs_range_items_v<Candidate, Kernel> != runs_group_items_v<Candidate, Kernel>) &&
        (runs_group_items_v<Candidate, Kernel> ? counts_groups_v<Candidate>
                                               : numbers_items_v<Candidate>);
} // namespace SushiSYCL
