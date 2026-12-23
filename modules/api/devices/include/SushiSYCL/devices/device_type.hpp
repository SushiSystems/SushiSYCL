/**************************************************************************/
/* device_type.hpp                                                        */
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
 * @file device_type.hpp
 * @brief Declares the kinds of device a program may ask for.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <SushiSYCL/devices/device_access.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info
        {
            /// @brief Names a kind of device.
            enum class device_type : unsigned int
            {
                cpu,         /**< A CPU. */
                gpu,         /**< A GPU. */
                accelerator, /**< Another processor that runs kernels. */
                custom,      /**< A processor with fixed functions only. */
                automatic,   /**< The device a program gets when it names none. */
                all,         /**< Every device. */
            };
        } // namespace info
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Returns the name SYCL has for @p kind.
    [[nodiscard]] constexpr sycl::info::device_type device_type_of(ProcessorKind kind) noexcept
    {
        switch (kind)
        {
            case ProcessorKind::Cpu: return sycl::info::device_type::cpu;
            case ProcessorKind::Gpu: return sycl::info::device_type::gpu;
            case ProcessorKind::Accelerator: return sycl::info::device_type::accelerator;
        }
        return sycl::info::device_type::custom;
    }
} // namespace SushiSYCL::Api
