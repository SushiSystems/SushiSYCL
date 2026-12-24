/**************************************************************************/
/* cuda_peers.hpp                                                         */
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
 * @file cuda_peers.hpp
 * @brief Declares the access of one device of CUDA to the memory of another.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/gpu_driver/peer_calls.hpp>

#include "cuda_open_device.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Opens the memory of other devices to the one it speaks for.
    class CudaPeers final : public GpuBackend::PeerCalls
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit CudaPeers(std::shared_ptr<const CudaOpenDevice> device) noexcept;

            [[nodiscard]] Result<bool> can_reach(const GpuBackend::PeerCalls& peer,
                                                 Runtime::PeerReach reach) override;
            Status enable(const GpuBackend::PeerCalls& peer) override;
            Status disable(const GpuBackend::PeerCalls& peer) override;

        private:
            std::shared_ptr<const CudaOpenDevice> device_;
    };
} // namespace SushiSYCL::CudaBackend
