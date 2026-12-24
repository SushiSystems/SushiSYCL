/**************************************************************************/
/* device_has.hpp                                                         */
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
 * @file device_has.hpp
 * @brief Declares the property that names the aspects a kernel needs.
 * @author Mustafa Garip
 * @see modules/extension/kernel_properties/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/property_lists/property_order.hpp>
#include <SushiSYCL/property_lists/property_value.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Holds the aspects a kernel needs.
    template <sycl::aspect... Aspects>
    struct NeededAspects
    {
            /// @brief Holds the aspects in the order of the property.
            static constexpr std::array<sycl::aspect, sizeof...(Aspects)> value{Aspects...};

            /// @brief Holds the question the library answers for each; one more keeps it from being
            /// empty.
            static constexpr const char* K_QUERIES[sizeof...(Aspects) + 1] = {
                Api::K_ASPECT_QUERIES[static_cast<std::size_t>(Aspects)]...};

            /// @brief Adds the property to what a kernel asks for.
            static constexpr void ask(GroupNeeds& /*groups*/, DeviceNeeds& device) noexcept
            {
                device.flags = K_QUERIES;
                device.flag_count = sizeof...(Aspects);
            }
    };
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Is the property `device_has`.
            struct device_has_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("device_has");

                    template <aspect... Aspects>
                    using value_t =
                        property_value<device_has_key, std::integral_constant<aspect, Aspects>...>;
            };

            /// @brief Holds any number of aspects.
            template <aspect... Aspects>
            struct property_value<device_has_key, std::integral_constant<aspect, Aspects>...>
                : SushiSYCL::Extension::NeededAspects<Aspects...>
            {
                    using key_t = device_has_key;
            };

            /// @brief Holds one aspect.
            template <aspect Aspect>
            struct property_value<device_has_key, std::integral_constant<aspect, Aspect>>
                : SushiSYCL::Extension::NeededAspects<Aspect>
            {
                    using key_t = device_has_key;
            };

            /// @brief Has the kernel launched on devices with all of these aspects alone.
            template <aspect... Aspects>
            inline constexpr device_has_key::value_t<Aspects...> device_has;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
