/**************************************************************************/
/* peer_calls.hpp                                                         */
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
 * @file peer_calls.hpp
 * @brief Declares what a driver does to open the memory of one device to another.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/peer_access/peer_access.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Names an open device to another one of the same driver.
    struct PeerDevice
    {
            int number = 0;          /**< Is the driver's number of the device. */
            ContextHandle context{}; /**< Is the context its memory belongs to. */
    };

    /// @brief Opens the memory of other devices to the one it speaks for; any thread may call it.
    /// @pre Every peer is another device of the same driver.
    class PeerCalls
    {
        public:
            virtual ~PeerCalls() = default;

            /// @brief Returns the device it speaks for, as others have to name it.
            [[nodiscard]] virtual PeerDevice device() const noexcept = 0;

            /// @brief Returns whether the hardware offers @p reach into the memory of @p peer.
            [[nodiscard]] virtual Result<bool> can_reach(const PeerDevice& peer,
                                                         Runtime::PeerReach reach) = 0;

            /// @brief Opens the memory of @p peer, which is closed.
            virtual Status enable(const PeerDevice& peer) = 0;

            /// @brief Closes the memory of @p peer, which is open.
            virtual Status disable(const PeerDevice& peer) = 0;
    };
} // namespace SushiSYCL::GpuBackend
