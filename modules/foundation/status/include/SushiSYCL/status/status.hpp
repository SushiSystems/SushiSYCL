/**************************************************************************/
/* status.hpp                                                             */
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
 * @file status.hpp
 * @brief Declares `Status`, the code every layer of SushiSYCL returns.
 * @author Mustafa Garip
 * @see modules/foundation/status/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>

namespace SushiSYCL
{
    /// @brief Says how an operation ended.
    enum class [[nodiscard]] Status : std::uint32_t
    {
        Ok,                /**< It succeeded. */
        NoDevice,          /**< No device answers the request. */
        OutOfDeviceMemory, /**< The device has no memory left for it. */
        OutOfHostMemory,   /**< The host has no memory left for it. */
        HostTaskFailed,    /**< A host task reported a failure. */
        SelfWait,          /**< The wait would have waited for itself. */
        TopologyMismatch,  /**< A graph update changes more than parameters. */
        Unsupported,       /**< The backend does not offer the operation. */
        BackendFailure,    /**< The backend refused the operation for another reason. */
        KernelFault,       /**< A kernel broke the device's context. */
        DeviceLost,        /**< The device stopped answering. */
    };

    /// @brief Returns whether every queue of the device reports @p status from now on.
    [[nodiscard]] constexpr bool is_device_fatal(Status status) noexcept
    {
        return status == Status::KernelFault || status == Status::DeviceLost;
    }

    /// @brief Returns the name of @p status as the source spells it.
    [[nodiscard]] constexpr std::string_view status_name(Status status) noexcept
    {
        switch (status)
        {
            case Status::Ok: return "Ok";
            case Status::NoDevice: return "NoDevice";
            case Status::OutOfDeviceMemory: return "OutOfDeviceMemory";
            case Status::OutOfHostMemory: return "OutOfHostMemory";
            case Status::HostTaskFailed: return "HostTaskFailed";
            case Status::SelfWait: return "SelfWait";
            case Status::TopologyMismatch: return "TopologyMismatch";
            case Status::Unsupported: return "Unsupported";
            case Status::BackendFailure: return "BackendFailure";
            case Status::KernelFault: return "KernelFault";
            case Status::DeviceLost: return "DeviceLost";
        }
        return "Unknown";
    }
} // namespace SushiSYCL
