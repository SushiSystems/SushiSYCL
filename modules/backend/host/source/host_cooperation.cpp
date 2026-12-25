/**************************************************************************/
/* host_cooperation.cpp                                                   */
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
 * @file host_cooperation.cpp
 * @brief Launches kernels of the CPU whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_cooperation.hpp"

#include "host_stream.hpp"

namespace SushiSYCL::HostBackend
{
    HostCooperation::HostCooperation(ResidentGroups& residents) noexcept : residents_(residents)
    {
    }

    Result<std::uint64_t> HostCooperation::most_groups(const Runtime::KernelLaunch& /*launch*/)
    {
        return std::uint64_t{residents_.most_groups()};
    }

    Status HostCooperation::launch(Runtime::Stream& stream, const Runtime::KernelLaunch& launch)
    {
        const Result<HostStream*> own = stream.as_own<HostStream>();
        if (!own)
        {
            return own.status();
        }
        const Status started = residents_.start();
        return started == Status::Ok ? own.value()->launch_together(launch, residents_) : started;
    }
} // namespace SushiSYCL::HostBackend
