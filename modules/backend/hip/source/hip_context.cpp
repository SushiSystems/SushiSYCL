/**************************************************************************/
/* hip_context.cpp                                                        */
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
 * @file hip_context.cpp
 * @brief Makes a device of HIP current.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_context.hpp"

#include "hip_vendor.hpp"

namespace SushiSYCL::HipBackend
{
    HipContext::HipContext(const HipApi& api, int device) noexcept : api_(api), device_(device)
    {
    }

    int HipContext::current(const HipApi& api) noexcept
    {
        int device = -1;
        return api.get_device(&device) == 0 ? device : -1;
    }

    void HipContext::restore(const HipApi& api, int previous) noexcept
    {
        if (previous >= 0)
        {
            static_cast<void>(api.set_device(previous));
        }
    }

    Status HipContext::open()
    {
        return enter();
    }

    Status HipContext::enter() const
    {
        return current(api_) == device_
                   ? Status::Ok
                   : CudaInterface::checked<HipVendor>(api_, api_.set_device.name(),
                                                       api_.set_device(device_));
    }

    int HipContext::handle() const noexcept
    {
        return device_;
    }
} // namespace SushiSYCL::HipBackend
