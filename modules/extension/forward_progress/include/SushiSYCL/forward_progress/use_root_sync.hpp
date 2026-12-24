/**************************************************************************/
/* use_root_sync.hpp                                                      */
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
 * @file use_root_sync.hpp
 * @brief Declares the property of a kernel whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see modules/extension/forward_progress/README.md
 */

#pragma once

#include <cstdint>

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
            /// @brief Is the property `use_root_sync`.
            struct use_root_sync_key
            {
                    /// @brief Sorts the property among others.
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("use_root_sync");

                    using value_t = property_value<use_root_sync_key>;
            };

            /// @brief Has no parameter.
            template <>
            struct property_value<use_root_sync_key>
            {
                    using key_t = use_root_sync_key;

                    /// @brief Adds the property to what a kernel asks for.
                    static constexpr void ask(SushiSYCL::GroupNeeds& groups,
                                              SushiSYCL::DeviceNeeds& /*device*/) noexcept
                    {
                        groups.runs_together = true;
                    }
            };

            /// @brief Has every work-group of the kernel run at once, so that they may wait for each
            /// other.
            inline constexpr use_root_sync_key::value_t use_root_sync;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
