/**************************************************************************/
/* gpu_peers.cpp                                                          */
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
 * @file gpu_peers.cpp
 * @brief Opens the memory of one GPU to another.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_peers.hpp"

#include <new>
#include <optional>

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Returns how @p peer is named, or nothing when it has no peers of this backend.
        std::optional<PeerDevice> device_of(Runtime::Context& peer) noexcept
        {
            auto* const access = peer.capability<Runtime::PeerAccessCapability>();
            if (access == nullptr)
            {
                return std::nullopt;
            }
            const Result<GpuPeers*> own = access->as_own<GpuPeers>();
            return own ? std::optional(own.value()->device()) : std::nullopt;
        }
    } // namespace

    GpuPeers::GpuPeers(PeerCalls& calls) noexcept : calls_(calls)
    {
    }

    Result<bool> GpuPeers::can_reach(Runtime::Context& peer, Runtime::PeerReach reach)
    {
        const std::optional<PeerDevice> other = device_of(peer);
        return other ? calls_.can_reach(*other, reach) : Result<bool>(false);
    }

    Result<bool> GpuPeers::enable(Runtime::Context& peer)
    {
        const std::optional<PeerDevice> other = device_of(peer);
        if (!other)
        {
            return Status::Unsupported;
        }
        const std::scoped_lock lock(mutex_);
        if (open_.contains(other->number))
        {
            return false;
        }
        const Result<bool> reaches = calls_.can_reach(*other, Runtime::PeerReach::Memory);
        if (!reaches || !reaches.value())
        {
            return reaches ? Status::Unsupported : reaches.status();
        }
        try
        {
            open_.insert(other->number);
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
        const Status status = calls_.enable(*other);
        if (status != Status::Ok)
        {
            open_.erase(other->number);
            return status;
        }
        return true;
    }

    Result<bool> GpuPeers::disable(Runtime::Context& peer)
    {
        const std::optional<PeerDevice> other = device_of(peer);
        const std::scoped_lock lock(mutex_);
        if (!other || open_.erase(other->number) == 0)
        {
            return false;
        }
        const Status status = calls_.disable(*other);
        return status == Status::Ok ? Result<bool>(true) : Result<bool>(status);
    }

    PeerDevice GpuPeers::device() const noexcept
    {
        return calls_.device();
    }
} // namespace SushiSYCL::GpuBackend
