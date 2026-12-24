/**************************************************************************/
/* peer_members.hpp                                                       */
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
 * @file peer_members.hpp
 * @brief Defines the members of a device for the memory of other devices.
 * @author Mustafa Garip
 * @see modules/extension/peer_memory/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/peer_memory/peer_access.hpp>
#include <SushiSYCL/peer_memory/peer_memory_access.hpp>

/// @brief Says that devices have the peer access of the oneAPI extension.
#define SYCL_EXT_ONEAPI_PEER_ACCESS 1

namespace sycl
{
    inline namespace sushisycl_v0
    {
        inline bool device::ext_oneapi_can_access_peer(const device& peer) const
        {
            return ext_oneapi_can_access_peer(peer, ext::oneapi::peer_access::access_supported);
        }

        inline bool device::ext_oneapi_can_access_peer(const device& peer,
                                                       ext::oneapi::peer_access use) const
        {
            bool answer = false;
            SushiSYCL::Api::require(SushiSYCL::Api::can_reach_peer(handle_, peer.handle_,
                                                                   static_cast<std::uint32_t>(use),
                                                                   answer),
                                    "the question for the memory of another device");
            return answer;
        }

        inline void device::ext_oneapi_enable_peer_access(const device& peer) const
        {
            bool has_changed = false;
            SushiSYCL::Api::require(SushiSYCL::Api::open_peer(handle_, peer.handle_, has_changed),
                                    "the access to the memory of another device");
            if (!has_changed)
            {
                throw exception(make_error_code(errc::invalid),
                                "the device has access to the memory of the other one");
            }
        }

        inline void device::ext_oneapi_disable_peer_access(const device& peer) const
        {
            bool has_changed = false;
            SushiSYCL::Api::require(SushiSYCL::Api::close_peer(handle_, peer.handle_, has_changed),
                                    "the end of the access to the memory of another device");
            if (!has_changed)
            {
                throw exception(make_error_code(errc::invalid),
                                "the device has no access to the memory of the other one");
            }
        }
    } // namespace sushisycl_v0
} // namespace sycl
