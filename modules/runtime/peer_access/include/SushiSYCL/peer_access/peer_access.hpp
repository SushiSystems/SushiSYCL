/**************************************************************************/
/* peer_access.hpp                                                        */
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
 * @file peer_access.hpp
 * @brief Declares how a device gets to the memory of another one.
 * @author Mustafa Garip
 * @see modules/runtime/peer_access/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>

#include <SushiSYCL/backend_interface/backend_object.hpp>
#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Says what a device does in the memory of another one.
    enum class PeerReach : std::uint32_t
    {
        Memory = 0,  /**< It reads and writes. */
        Atomics = 1, /**< It also updates it atomically, beside its owner. */
    };

    /// @brief Lets the kernels of one context use the USM of another device; any thread may call it.
    class PeerAccessCapability : public BackendObject
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "peer_access";

            /// @brief Returns whether the hardware offers @p reach into the memory of @p peer, which
            /// no hardware does for the device of another backend.
            [[nodiscard]] virtual Result<bool> can_reach(Context& peer, PeerReach reach) = 0;

            /// @brief Opens the memory of @p peer to this context, and not the other way.
            /// @return Whether it was closed before, or `Status::Unsupported` when it stays closed.
            [[nodiscard]] virtual Result<bool> enable(Context& peer) = 0;

            /// @brief Closes the memory of @p peer to this context.
            /// @return Whether it was open before.
            [[nodiscard]] virtual Result<bool> disable(Context& peer) = 0;
    };
} // namespace SushiSYCL::Runtime
