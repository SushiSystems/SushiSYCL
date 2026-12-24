/**************************************************************************/
/* hip_peers.cpp                                                          */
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
 * @file hip_peers.cpp
 * @brief Opens the memory of one device of HIP to another.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_peers.hpp"

#include <utility>

namespace SushiSYCL::HipBackend
{
    HipPeers::HipPeers(std::shared_ptr<const HipOpenDevice> device) noexcept
        : device_(std::move(device))
    {
    }

    Result<bool> HipPeers::can_reach(const GpuBackend::PeerCalls& peer, Runtime::PeerReach reach)
    {
        const int other = static_cast<const HipPeers&>(peer).device_->number();
        const HipApi& api = device_->api();
        int answer = 0;
        const Status status =
            reach == Runtime::PeerReach::Memory
                ? device_->call("hipDeviceCanAccessPeer", api.device_can_access_peer, &answer,
                                device_->number(), other)
                : device_->call("hipDeviceGetP2PAttribute", api.device_get_p2p_attribute, &answer,
                                K_PEER_ATOMICS, device_->number(), other);
        return status == Status::Ok ? Result<bool>(answer != 0) : Result<bool>(status);
    }

    Status HipPeers::enable(const GpuBackend::PeerCalls& peer)
    {
        return device_->call("hipDeviceEnablePeerAccess", device_->api().enable_peer_access,
                             static_cast<const HipPeers&>(peer).device_->number(), 0U);
    }

    Status HipPeers::disable(const GpuBackend::PeerCalls& peer)
    {
        return device_->call("hipDeviceDisablePeerAccess", device_->api().disable_peer_access,
                             static_cast<const HipPeers&>(peer).device_->number());
    }
} // namespace SushiSYCL::HipBackend
