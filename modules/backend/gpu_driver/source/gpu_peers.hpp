/**************************************************************************/
/* gpu_peers.hpp                                                          */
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
 * @file gpu_peers.hpp
 * @brief Declares which other GPUs a GPU's kernels reach the memory of.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <mutex>
#include <set>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/gpu_driver/peer_calls.hpp>
#include <SushiSYCL/peer_access/peer_access.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Opens the memory of other GPUs and remembers which are open.
    class GpuPeers final : public Runtime::OwnObject<GpuPeers, Runtime::PeerAccessCapability>
    {
        public:
            /// @brief Calls @p calls.
            explicit GpuPeers(PeerCalls& calls) noexcept;

            [[nodiscard]] Result<bool> can_reach(Runtime::Context& peer,
                                                 Runtime::PeerReach reach) override;
            [[nodiscard]] Result<bool> enable(Runtime::Context& peer) override;
            [[nodiscard]] Result<bool> disable(Runtime::Context& peer) override;

            /// @brief Returns how other devices name this one.
            [[nodiscard]] PeerDevice device() const noexcept;

        private:
            PeerCalls& calls_;
            std::mutex mutex_;
            std::set<int> open_; /**< Holds the numbers of the devices whose memory is open. */
    };
} // namespace SushiSYCL::GpuBackend
