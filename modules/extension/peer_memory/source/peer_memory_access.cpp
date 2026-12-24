/**************************************************************************/
/* peer_memory_access.cpp                                                 */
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
 * @file peer_memory_access.cpp
 * @brief Opens the memory of one device to another through their backend.
 * @author Mustafa Garip
 * @see modules/extension/peer_memory/README.md
 */

#include <SushiSYCL/peer_memory/peer_memory_access.hpp>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/peer_access/peer_access.hpp>
#include <SushiSYCL/peer_memory/peer_access.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        // A program names a use by the number the runtime gives it.
        static_assert(static_cast<int>(sycl::ext::oneapi::peer_access::access_supported) ==
                          static_cast<int>(Runtime::PeerReach::Memory) &&
                      static_cast<int>(sycl::ext::oneapi::peer_access::atomics_supported) ==
                          static_cast<int>(Runtime::PeerReach::Atomics));

        /// @brief Calls @p use with the peer access of @p device and the context of @p peer, or
        /// returns @p otherwise where there is none.
        template <typename Use>
        Result<bool> with_peer(DeviceHandle device, DeviceHandle peer, Result<bool> otherwise,
                               const Use& use)
        {
            if (device == peer || &device->backend() != &peer->backend())
            {
                return otherwise;
            }
            const Result<Runtime::Context*> own = device->context();
            const Result<Runtime::Context*> other = peer->context();
            if (!own || !other)
            {
                return own ? other.status() : own.status();
            }
            auto* const access = own.value()->capability<Runtime::PeerAccessCapability>();
            return access == nullptr ? otherwise : use(*access, *other.value());
        }

        /// @brief Runs @p ask at the library's boundary and puts what it finds into @p answer.
        template <typename Ask>
        Status answer_with(const char* action, bool& answer, const Ask& ask) noexcept
        {
            return at_boundary(action,
                               [&]
                               {
                                   const Result<bool> found = ask();
                                   answer = found && found.value();
                                   return found.status();
                               });
        }
    } // namespace

    Status can_reach_peer(DeviceHandle device, DeviceHandle peer, std::uint32_t use,
                          bool& answer) noexcept
    {
        return answer_with(
            "a question for a peer", answer,
            [&]
            {
                return with_peer(
                    device, peer, false,
                    [use](Runtime::PeerAccessCapability& access, Runtime::Context& other)
                    {
                        return access.can_reach(other, static_cast<Runtime::PeerReach>(use));
                    });
            });
    }

    Status open_peer(DeviceHandle device, DeviceHandle peer, bool& has_changed) noexcept
    {
        return answer_with(
            "the access to a peer", has_changed,
            [&]
            {
                return with_peer(device, peer, Status::Unsupported,
                                 [](Runtime::PeerAccessCapability& access, Runtime::Context& other)
                                 {
                                     return access.enable(other);
                                 });
            });
    }

    Status close_peer(DeviceHandle device, DeviceHandle peer, bool& has_changed) noexcept
    {
        return answer_with(
            "the end of the access to a peer", has_changed,
            [&]
            {
                return with_peer(device, peer, false,
                                 [](Runtime::PeerAccessCapability& access, Runtime::Context& other)
                                 {
                                     return access.disable(other);
                                 });
            });
    }
} // namespace SushiSYCL::Api
