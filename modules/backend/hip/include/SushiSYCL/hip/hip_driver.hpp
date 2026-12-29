/**************************************************************************/
/* hip_driver.hpp                                                         */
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
 * @file hip_driver.hpp
 * @brief Declares what opens an AMD GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <cstdint>
#include <memory>

#include <SushiSYCL/gpu_driver/gpu_driver.hpp>
#include <SushiSYCL/hip/driver_api.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Names what shows that a wait of HIP waited for its commands.
    enum class WaitCheck : std::uint8_t
    {
        Driver, /**< The answer of the wait itself. */
        Ticket, /**< A number the GPU writes behind the commands. */
    };

    /// @brief Opens the device @p device of @p api; every call of the result makes the device
    /// current on its thread first when another one is. Its waits are checked as the platform needs.
    [[nodiscard]] Result<GpuBackend::GpuDriver> open_hip_driver(std::shared_ptr<const HipApi> api,
                                                                int device);

    /// @brief Opens a device as `open_hip_driver` does, with waits checked by @p check.
    [[nodiscard]] Result<GpuBackend::GpuDriver>
    open_checked_hip_driver(std::shared_ptr<const HipApi> api, int device, WaitCheck check);
} // namespace SushiSYCL::HipBackend
