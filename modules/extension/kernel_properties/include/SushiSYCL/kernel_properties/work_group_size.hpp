/**************************************************************************/
/* work_group_size.hpp                                                    */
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
 * @file work_group_size.hpp
 * @brief Declares the properties that size the work-groups of a kernel.
 * @author Mustafa Garip
 * @see modules/extension/kernel_properties/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/kernel_properties/work_item_counts.hpp>
#include <SushiSYCL/property_lists/property_order.hpp>
#include <SushiSYCL/property_lists/property_value.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Fixes the size of a kernel's work-groups.
    template <std::size_t... Counts>
    struct FixedGroups : WorkItemCounts<Counts...>
    {
            /// @brief Adds the property to what a kernel asks for.
            static constexpr void ask(GroupNeeds& groups, DeviceNeeds& /*device*/) noexcept
            {
                note_dimensions<WorkItemCounts<Counts...>>(groups.dimensions);
                groups.size = WorkItemCounts<Counts...>::work_size();
            }
    };

    /// @brief Expects a size of a kernel's work-groups and allows any.
    template <std::size_t... Counts>
    struct ExpectedGroups : WorkItemCounts<Counts...>
    {
            /// @brief Asks for nothing; every compiler sees the size at the launch alone.
            static constexpr void ask(GroupNeeds& /*groups*/, DeviceNeeds& /*device*/) noexcept
            {
            }
    };

    /// @brief Limits a kernel's work-groups in each dimension.
    template <std::size_t... Counts>
    struct LimitedGroups : WorkItemCounts<Counts...>
    {
            /// @brief Adds the property to what a kernel asks for.
            static constexpr void ask(GroupNeeds& groups, DeviceNeeds& /*device*/) noexcept
            {
                note_dimensions<WorkItemCounts<Counts...>>(groups.dimensions);
                groups.largest_size = WorkItemCounts<Counts...>::work_size();
            }
    };
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Is the property `work_group_size`.
            struct work_group_size_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("work_group_size");

                    template <std::size_t... Dims>
                    using value_t = property_value<work_group_size_key,
                                                   std::integral_constant<std::size_t, Dims>...>;
            };

            /// @brief Is the property `work_group_size_hint`.
            struct work_group_size_hint_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("work_group_size_hint");

                    template <std::size_t... Dims>
                    using value_t = property_value<work_group_size_hint_key,
                                                   std::integral_constant<std::size_t, Dims>...>;
            };

            /// @brief Is the property `max_work_group_size`.
            struct max_work_group_size_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("max_work_group_size");

                    template <std::size_t... Dims>
                    using value_t = property_value<max_work_group_size_key,
                                                   std::integral_constant<std::size_t, Dims>...>;
            };

            /// @brief Is the property `max_linear_work_group_size`.
            struct max_linear_work_group_size_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("max_linear_work_group_size");

                    template <std::size_t Size>
                    using value_t = property_value<max_linear_work_group_size_key,
                                                   std::integral_constant<std::size_t, Size>>;
            };

            /// @brief Holds the size of a work-group in two or three dimensions.
            template <std::size_t... Dims>
            struct property_value<work_group_size_key, std::integral_constant<std::size_t, Dims>...>
                : SushiSYCL::Extension::FixedGroups<Dims...>
            {
                    using key_t = work_group_size_key;
            };

            /// @brief Holds the size of a work-group in one dimension.
            template <std::size_t Size>
            struct property_value<work_group_size_key, std::integral_constant<std::size_t, Size>>
                : SushiSYCL::Extension::FixedGroups<Size>
            {
                    using key_t = work_group_size_key;
            };

            /// @brief Holds the expected size of a work-group in two or three dimensions.
            template <std::size_t... Dims>
            struct property_value<work_group_size_hint_key,
                                  std::integral_constant<std::size_t, Dims>...>
                : SushiSYCL::Extension::ExpectedGroups<Dims...>
            {
                    using key_t = work_group_size_hint_key;
            };

            /// @brief Holds the expected size of a work-group in one dimension.
            template <std::size_t Size>
            struct property_value<work_group_size_hint_key,
                                  std::integral_constant<std::size_t, Size>>
                : SushiSYCL::Extension::ExpectedGroups<Size>
            {
                    using key_t = work_group_size_hint_key;
            };

            /// @brief Holds the largest size of a work-group in two or three dimensions.
            template <std::size_t... Dims>
            struct property_value<max_work_group_size_key,
                                  std::integral_constant<std::size_t, Dims>...>
                : SushiSYCL::Extension::LimitedGroups<Dims...>
            {
                    using key_t = max_work_group_size_key;
            };

            /// @brief Holds the largest size of a work-group in one dimension.
            template <std::size_t Size>
            struct property_value<max_work_group_size_key,
                                  std::integral_constant<std::size_t, Size>>
                : SushiSYCL::Extension::LimitedGroups<Size>
            {
                    using key_t = max_work_group_size_key;
            };

            /// @brief Holds the largest number of work-items in a work-group.
            template <std::size_t Size>
            struct property_value<max_linear_work_group_size_key,
                                  std::integral_constant<std::size_t, Size>>
            {
                    static_assert(Size > 0, "A work-group has work-items.");

                    using key_t = max_linear_work_group_size_key;
                    using value_t = std::integral_constant<std::size_t, Size>;

                    /// @brief Is the number.
                    static constexpr std::size_t value = Size;

                    /// @brief Adds the property to what a kernel asks for.
                    static constexpr void ask(SushiSYCL::GroupNeeds& groups,
                                              SushiSYCL::DeviceNeeds& /*device*/) noexcept
                    {
                        groups.largest_count = Size;
                    }
            };

            /// @brief Has the kernel launched with work-groups of this size alone.
            template <std::size_t... Dims>
            inline constexpr work_group_size_key::value_t<Dims...> work_group_size;

            /// @brief Says that the kernel is mostly launched with work-groups of this size.
            template <std::size_t... Dims>
            inline constexpr work_group_size_hint_key::value_t<Dims...> work_group_size_hint;

            /// @brief Promises that no work-group of the kernel is larger in a dimension.
            template <std::size_t... Dims>
            inline constexpr max_work_group_size_key::value_t<Dims...> max_work_group_size;

            /// @brief Promises that no work-group of the kernel has more work-items.
            template <std::size_t Size>
            inline constexpr max_linear_work_group_size_key::value_t<Size>
                max_linear_work_group_size;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
