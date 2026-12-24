/**************************************************************************/
/* hip_open_device.cpp                                                    */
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
 * @file hip_open_device.cpp
 * @brief Opens a device of HIP and enters it before a call.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_open_device.hpp"

#include <utility>

namespace SushiSYCL::HipBackend
{
    Result<std::shared_ptr<const HipOpenDevice>>
    HipOpenDevice::open(std::shared_ptr<const HipApi> api, int device)
    {
        if (const int error = api->set_device(device); error != 0)
        {
            log_hip_error(*api, "hipSetDevice", error);
            return GpuBackend::driver_status(error);
        }
        return std::shared_ptr<const HipOpenDevice>(new HipOpenDevice(std::move(api), device));
    }

    HipOpenDevice::HipOpenDevice(std::shared_ptr<const HipApi> api, int number) noexcept
        : api_(std::move(api)), number_(number)
    {
    }

    Status HipOpenDevice::enter() const
    {
        int current = -1;
        if (api_->get_device(&current) == 0 && current == number_)
        {
            return Status::Ok;
        }
        const int error = api_->set_device(number_);
        if (error != 0)
        {
            log_hip_error(*api_, "hipSetDevice", error);
        }
        return GpuBackend::driver_status(error);
    }
} // namespace SushiSYCL::HipBackend
