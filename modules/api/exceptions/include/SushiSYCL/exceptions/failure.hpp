/**************************************************************************/
/* failure.hpp                                                            */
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
 * @file failure.hpp
 * @brief Turns a status of the library into the exception of SYCL.
 * @author Mustafa Garip
 * @see modules/api/exceptions/README.md
 */

#pragma once

#include <string>

#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/status/status_name.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns the code SYCL gives the failure @p status.
    [[nodiscard]] inline sycl::errc errc_of(Status status) noexcept
    {
        switch (status)
        {
            case Status::Ok: return sycl::errc::success;
            case Status::OutOfDeviceMemory:
            case Status::OutOfHostMemory: return sycl::errc::memory_allocation;
            case Status::SelfWait:
            case Status::TopologyMismatch:
            case Status::GraphMisuse: return sycl::errc::invalid;
            case Status::Unsupported:
            case Status::WeakerProgress: return sycl::errc::feature_not_supported;
            case Status::InvalidGroupSize: return sycl::errc::nd_range;
            case Status::NoDevice:
            case Status::HostTaskFailed:
            case Status::ForeignObject:
            case Status::BackendFailure:
            case Status::KernelFault:
            case Status::DeviceLost: return sycl::errc::runtime;
        }
        return sycl::errc::runtime;
    }

    /// @brief Returns the exception of the failure @p status of @p action.
    /// @param action Names what failed, as in "a copy".
    [[nodiscard]] inline sycl::exception failure_of(Status status, const char* action)
    {
        return {make_error_code(errc_of(status)),
                std::string(action) + " failed: " + std::string(status_name(status))};
    }

    /// @brief Throws the failure @p status of @p action, unless there is none.
    inline void require(Status status, const char* action)
    {
        if (status != Status::Ok)
        {
            throw failure_of(status, action);
        }
    }
} // namespace SushiSYCL::Api
