/**************************************************************************/
/* recording_peers.hpp                                                    */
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
 * @file recording_peers.hpp
 * @brief Declares access to another device's memory that is only written down.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/peer_calls.hpp>

#include "driver_record.hpp"

/// @brief Answers from a `DriverRecord` and writes down what is opened and closed.
class RecordingPeers final : public SushiSYCL::GpuBackend::PeerCalls
{
        using Status = SushiSYCL::Status;

    public:
        /// @brief Writes to @p record.
        explicit RecordingPeers(DriverRecord& record) : record_(record)
        {
        }

        [[nodiscard]] SushiSYCL::GpuBackend::PeerDevice device() const noexcept override
        {
            return {};
        }

        SushiSYCL::Result<bool> can_reach(const SushiSYCL::GpuBackend::PeerDevice&,
                                          SushiSYCL::Runtime::PeerReach reach) override
        {
            // The devices of the tests never update each other's memory atomically.
            return record_.reaches_peers && reach == SushiSYCL::Runtime::PeerReach::Memory;
        }

        Status enable(const SushiSYCL::GpuBackend::PeerDevice&) override
        {
            return record_.note("enable_peer");
        }

        Status disable(const SushiSYCL::GpuBackend::PeerDevice&) override
        {
            return record_.note("disable_peer");
        }

    private:
        DriverRecord& record_;
};
