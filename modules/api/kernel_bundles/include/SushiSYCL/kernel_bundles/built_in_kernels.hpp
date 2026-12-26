/**************************************************************************/
/* built_in_kernels.hpp                                                   */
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
 * @file built_in_kernels.hpp
 * @brief Declares the question which kernels a device brings along.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>
#include <SushiSYCL/kernel_bundles/kernel_id.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info::device
        {
            /// @brief Asks which kernels the device has without the program.
            struct built_in_kernel_ids : SushiSYCL::Api::DeviceQuestion
            {
                    using return_type = std::vector<kernel_id>;

                    /// @brief Returns none.
                    static return_type read(SushiSYCL::Api::DeviceHandle /*device*/)
                    {
                        return {};
                    }
            };
        } // namespace info::device
    } // namespace sushisycl_v0
} // namespace sycl
