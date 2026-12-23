/**************************************************************************/
/* host_backend.cpp                                                       */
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
 * @file host_backend.cpp
 * @brief Defines the backend that runs kernels on the CPU.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <memory>
#include <string>
#include <utility>

#include <SushiSYCL/version/version.hpp>

#include "host_device.hpp"

namespace SushiSYCL::HostBackend
{
    HostBackend::HostBackend(CpuInfo cpu) : cpu_(std::move(cpu))
    {
    }

    std::string_view HostBackend::name() const noexcept
    {
        return "host";
    }

    std::uint32_t HostBackend::number() const noexcept
    {
        return K_NUMBER;
    }

    std::vector<Runtime::Platform> HostBackend::find_platforms()
    {
        Runtime::Platform platform;
        platform.name = "SushiSYCL host";
        platform.vendor = "Sushi Systems";
        platform.version = std::string(K_VERSION_STRING);
        platform.devices.push_back(std::make_unique<HostDevice>(cpu_));

        std::vector<Runtime::Platform> platforms;
        platforms.push_back(std::move(platform));
        return platforms;
    }
} // namespace SushiSYCL::HostBackend
