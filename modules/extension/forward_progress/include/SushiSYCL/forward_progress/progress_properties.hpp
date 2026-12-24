/**************************************************************************/
/* progress_properties.hpp                                                */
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
 * @file progress_properties.hpp
 * @brief Declares the properties by which a kernel asks that the parts of its launch go on.
 * @author Mustafa Garip
 * @see modules/extension/forward_progress/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/forward_progress/execution_scope.hpp>
#include <SushiSYCL/forward_progress/forward_progress_guarantee.hpp>
#include <SushiSYCL/forward_progress/progress_rules.hpp>
#include <SushiSYCL/property_lists/property_order.hpp>
#include <SushiSYCL/property_lists/property_value.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Asks that the threads of @p Scope go on as @p Guarantee says, relative to
    /// @p CoordinationScope.
    template <sycl::ext::oneapi::experimental::execution_scope Scope,
              sycl::ext::oneapi::experimental::forward_progress_guarantee Guarantee,
              sycl::ext::oneapi::experimental::execution_scope CoordinationScope>
    struct NeededProgress
    {
            /// @brief Adds the property to what a kernel asks for.
            static constexpr void ask(GroupNeeds& /*groups*/, DeviceNeeds& device) noexcept
            {
                raise_progress<Scope, CoordinationScope>(device.progress, strength_of(Guarantee));
            }
    };
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Is the property `work_group_progress`.
            struct work_group_progress_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("work_group_progress");

                    template <forward_progress_guarantee Guarantee,
                              execution_scope CoordinationScope>
                    using value_t = property_value<
                        work_group_progress_key,
                        std::integral_constant<forward_progress_guarantee, Guarantee>,
                        std::integral_constant<execution_scope, CoordinationScope>>;
            };

            /// @brief Is the property `sub_group_progress`.
            struct sub_group_progress_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("sub_group_progress");

                    template <forward_progress_guarantee Guarantee,
                              execution_scope CoordinationScope>
                    using value_t = property_value<
                        sub_group_progress_key,
                        std::integral_constant<forward_progress_guarantee, Guarantee>,
                        std::integral_constant<execution_scope, CoordinationScope>>;
            };

            /// @brief Is the property `work_item_progress`.
            struct work_item_progress_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("work_item_progress");

                    template <forward_progress_guarantee Guarantee,
                              execution_scope CoordinationScope>
                    using value_t = property_value<
                        work_item_progress_key,
                        std::integral_constant<forward_progress_guarantee, Guarantee>,
                        std::integral_constant<execution_scope, CoordinationScope>>;
            };

            /// @brief Holds the promise about work-groups and the scope it is relative to.
            template <forward_progress_guarantee Guarantee, execution_scope CoordinationScope>
            struct property_value<work_group_progress_key,
                                  std::integral_constant<forward_progress_guarantee, Guarantee>,
                                  std::integral_constant<execution_scope, CoordinationScope>>
                : SushiSYCL::Extension::NeededProgress<execution_scope::work_group, Guarantee,
                                                       CoordinationScope>
            {
                    using key_t = work_group_progress_key;
            };

            /// @brief Holds the promise about sub-groups and the scope it is relative to.
            template <forward_progress_guarantee Guarantee, execution_scope CoordinationScope>
            struct property_value<sub_group_progress_key,
                                  std::integral_constant<forward_progress_guarantee, Guarantee>,
                                  std::integral_constant<execution_scope, CoordinationScope>>
                : SushiSYCL::Extension::NeededProgress<execution_scope::sub_group, Guarantee,
                                                       CoordinationScope>
            {
                    using key_t = sub_group_progress_key;
            };

            /// @brief Holds the promise about work-items and the scope it is relative to.
            template <forward_progress_guarantee Guarantee, execution_scope CoordinationScope>
            struct property_value<work_item_progress_key,
                                  std::integral_constant<forward_progress_guarantee, Guarantee>,
                                  std::integral_constant<execution_scope, CoordinationScope>>
                : SushiSYCL::Extension::NeededProgress<execution_scope::work_item, Guarantee,
                                                       CoordinationScope>
            {
                    using key_t = work_item_progress_key;
            };

            /// @brief Has the kernel launched where its work-groups go on this surely.
            template <forward_progress_guarantee Guarantee, execution_scope CoordinationScope>
            inline constexpr work_group_progress_key::value_t<Guarantee, CoordinationScope>
                work_group_progress;

            /// @brief Has the kernel launched where its sub-groups go on this surely.
            template <forward_progress_guarantee Guarantee, execution_scope CoordinationScope>
            inline constexpr sub_group_progress_key::value_t<Guarantee, CoordinationScope>
                sub_group_progress;

            /// @brief Has the kernel launched where its work-items go on this surely.
            template <forward_progress_guarantee Guarantee, execution_scope CoordinationScope>
            inline constexpr work_item_progress_key::value_t<Guarantee, CoordinationScope>
                work_item_progress;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
