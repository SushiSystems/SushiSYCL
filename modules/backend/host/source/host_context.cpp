/**************************************************************************/
/* host_context.cpp                                                       */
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
 * @file host_context.cpp
 * @brief Defines the creation of the host device's streams and markers.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_context.hpp"

#include <new>

#include "host_marker.hpp"
#include "host_stream.hpp"

namespace SushiSYCL::HostBackend
{
    HostContext::HostContext(std::uint32_t worker_count, std::uint64_t largest_allocation)
        : memory_(largest_allocation),
          residents_(worker_count),
          cooperation_(residents_),
          workers_(worker_count)
    {
    }

    Result<std::unique_ptr<Runtime::Stream>> HostContext::create_stream()
    {
        try
        {
            return std::unique_ptr<Runtime::Stream>(std::make_unique<HostStream>(workers_));
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    Result<std::unique_ptr<Runtime::Marker>>
    HostContext::create_marker(Runtime::MarkerTiming timing)
    {
        try
        {
            return std::unique_ptr<Runtime::Marker>(std::make_unique<HostMarker>(timing));
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    Runtime::Memory& HostContext::memory() noexcept
    {
        return memory_;
    }

    Runtime::KernelLoader& HostContext::kernels() noexcept
    {
        return kernels_;
    }

    void* HostContext::find_capability(std::string_view name) noexcept
    {
        if (name == Runtime::CooperativeLaunchCapability::K_CAPABILITY_NAME)
        {
            return static_cast<Runtime::CooperativeLaunchCapability*>(&cooperation_);
        }
        return nullptr;
    }
} // namespace SushiSYCL::HostBackend
