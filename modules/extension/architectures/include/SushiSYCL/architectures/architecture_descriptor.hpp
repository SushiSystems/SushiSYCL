/**************************************************************************/
/* architecture_descriptor.hpp                                            */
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
 * @file architecture_descriptor.hpp
 * @brief Asks a device for its architecture.
 * @author Mustafa Garip
 * @see modules/extension/architectures/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/architectures/arch_category.hpp>
#include <SushiSYCL/architectures/architecture.hpp>
#include <SushiSYCL/architectures/listed_architecture.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>
#include <SushiSYCL/status/status.hpp>

/// @brief Is the version of `sycl_ext_oneapi_device_architecture` SushiSYCL has.
#define SYCL_EXT_ONEAPI_DEVICE_ARCHITECTURE 1

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::info::device
        {
            /// @brief Asks for the architecture of a device.
            struct architecture : SushiSYCL::Api::DeviceQuestion
            {
                    using return_type = experimental::architecture;

                    /// @brief Returns the answer of @p device, `unknown` for one without any.
                    static return_type read(SushiSYCL::Api::DeviceHandle device)
                    {
                        std::uint64_t number = 0;
                        const SushiSYCL::Status status =
                            SushiSYCL::Api::ask_number(device, "device_architecture", number);
                        return status == SushiSYCL::Status::Ok
                                   ? SushiSYCL::Extension::listed_architecture(number)
                                   : return_type::unknown;
                    }
            };
        } // namespace ext::oneapi::experimental::info::device

        inline bool device::ext_oneapi_architecture_is(
            ext::oneapi::experimental::architecture architecture) const
        {
            return get_info<ext::oneapi::experimental::info::device::architecture>() ==
                   architecture;
        }

        inline bool
        device::ext_oneapi_architecture_is(ext::oneapi::experimental::arch_category category) const
        {
            return SushiSYCL::Extension::is_in_category(
                get_info<ext::oneapi::experimental::info::device::architecture>(), category);
        }
    } // namespace sushisycl_v0
} // namespace sycl
