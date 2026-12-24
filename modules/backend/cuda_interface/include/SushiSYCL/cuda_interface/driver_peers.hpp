/**************************************************************************/
/* driver_peers.hpp                                                       */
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
 * @file driver_peers.hpp
 * @brief Declares DriverPeers, the access of one device to the memory of another.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/peer_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Opens the memory of other devices to the one it speaks for.
    template <Vendor Type>
    class DriverPeers final : public GpuBackend::PeerCalls
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit DriverPeers(std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            [[nodiscard]] Result<bool> can_reach(const GpuBackend::PeerCalls& peer,
                                                 Runtime::PeerReach reach) override
            {
                const int other = device_of(peer).number();
                const typename Type::Api& api = device_->api();
                int answer = 0;
                const Status status =
                    reach == Runtime::PeerReach::Memory
                        ? device_->call(api.device_can_access_peer, &answer, device_->number(),
                                        other)
                        : device_->call(api.device_get_p2p_attribute, &answer, Type::K_PEER_ATOMICS,
                                        device_->number(), other);
                if (status != Status::Ok)
                {
                    return status;
                }
                return answer != 0;
            }

            Status enable(const GpuBackend::PeerCalls& peer) override
            {
                return device_->call(device_->api().enable_peer_access,
                                     device_of(peer).context().handle(), 0U);
            }

            Status disable(const GpuBackend::PeerCalls& peer) override
            {
                return device_->call(device_->api().disable_peer_access,
                                     device_of(peer).context().handle());
            }

        private:
            /// @brief Returns the device @p peer speaks for, which is of the same vendor.
            [[nodiscard]] static const OpenDevice<Type>&
            device_of(const GpuBackend::PeerCalls& peer) noexcept
            {
                return *static_cast<const DriverPeers&>(peer).device_;
            }

            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface
