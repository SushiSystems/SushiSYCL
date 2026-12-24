/**************************************************************************/
/* level_zero_status.hpp                                                  */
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
 * @file level_zero_status.hpp
 * @brief Says what an error of Level Zero means to the runtime.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Returns what the result @p code of Level Zero means; one that names no cause the
    /// runtime knows is a `Status::BackendFailure`.
    [[nodiscard]] constexpr Status level_zero_status(int code) noexcept
    {
        switch (code)
        {
            case 0: return Status::Ok;
            // The device is lost, or needs a reset.
            case 0x70000001:
            case 0x70000006: return Status::DeviceLost;
            case 0x70000002: return Status::OutOfHostMemory;
            case 0x70000003: return Status::OutOfDeviceMemory;
            // The module does not compile or link for the device.
            case 0x70000004:
            case 0x70000005:
            // The driver or the device lacks the version, the feature, the size or the alignment.
            case 0x78000002:
            case 0x78000003:
            case 0x78000009:
            case 0x7800000a:
            // The code is damaged, or has no such kernel.
            case 0x7800000f:
            case 0x78000011:
            // A launch has a group size or a number of groups the device does not take.
            case 0x78000013:
            case 0x78000014: return Status::Unsupported;
            // No driver is there, or it cannot start.
            case 0x70020000:
            case 0x78000001: return Status::NoDevice;
            default: return Status::BackendFailure;
        }
    }

    /// @brief Is the driver's answer that an event is not signalled yet.
    inline constexpr int K_NOT_READY = 1;
} // namespace SushiSYCL::LevelZeroBackend
