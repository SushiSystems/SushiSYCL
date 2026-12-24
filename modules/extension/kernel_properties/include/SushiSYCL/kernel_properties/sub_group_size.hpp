/**************************************************************************/
/* sub_group_size.hpp                                                     */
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
 * @file sub_group_size.hpp
 * @brief Declares the property that fixes the size of a kernel's sub-groups.
 * @author Mustafa Garip
 * @see modules/extension/kernel_properties/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/property_lists/property_order.hpp>
#include <SushiSYCL/property_lists/property_value.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Is the property `sub_group_size`.
            struct sub_group_size_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("sub_group_size");

                    template <std::uint32_t Size>
                    using value_t = property_value<sub_group_size_key,
                                                   std::integral_constant<std::uint32_t, Size>>;
            };

            /// @brief Holds the number of work-items in a sub-group.
            template <std::uint32_t Size>
            struct property_value<sub_group_size_key, std::integral_constant<std::uint32_t, Size>>
            {
                    static_assert(Size > 0, "A sub-group has work-items.");

                    using key_t = sub_group_size_key;
                    using value_t = std::integral_constant<std::uint32_t, Size>;

                    /// @brief Is the number.
                    static constexpr std::uint32_t value = Size;

                    /// @brief Adds the property to what a kernel asks for.
                    static constexpr void ask(SushiSYCL::GroupNeeds& /*groups*/,
                                              SushiSYCL::DeviceNeeds& device) noexcept
                    {
                        device.sub_group_size = Size;
                    }
            };

            /// @brief Has the kernel compiled and run with sub-groups of this size.
            template <std::uint32_t Size>
            inline constexpr sub_group_size_key::value_t<Size> sub_group_size;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
