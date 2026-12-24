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

#include "gpu_context.hpp"

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Returns the calls of @p peer, a context of the same backend, or null without any.
        PeerCalls* calls_of(Runtime::Context& peer) noexcept
        {
            return static_cast<GpuContext&>(peer).peer_calls();
        }
    } // namespace

    GpuPeers::GpuPeers(PeerCalls& calls) noexcept : calls_(calls)
    {
    }

    Result<bool> GpuPeers::can_reach(Runtime::Context& peer, Runtime::PeerReach reach)
    {
        const PeerCalls* const other = calls_of(peer);
        return other == nullptr ? Result<bool>(false) : calls_.can_reach(*other, reach);
    }

    Result<bool> GpuPeers::enable(Runtime::Context& peer)
    {
        const PeerCalls* const other = calls_of(peer);
        const std::scoped_lock lock(mutex_);
        if (open_.contains(other))
        {
            return false;
        }
        const Result<bool> reaches = can_reach(peer, Runtime::PeerReach::Memory);
        if (!reaches || !reaches.value())
        {
            return reaches ? Status::Unsupported : reaches.status();
        }
        try
        {
            open_.insert(other);
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
        const Status status = calls_.enable(*other);
        if (status != Status::Ok)
        {
            open_.erase(other);
            return status;
        }
        return true;
    }

    Result<bool> GpuPeers::disable(Runtime::Context& peer)
    {
        const PeerCalls* const other = calls_of(peer);
        const std::scoped_lock lock(mutex_);
        if (open_.erase(other) == 0)
        {
            return false;
        }
        const Status status = calls_.disable(*other);
        return status == Status::Ok ? Result<bool>(true) : Result<bool>(status);
    }
} // namespace SushiSYCL::GpuBackend
