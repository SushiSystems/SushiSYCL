/**************************************************************************/
/* test_peer_members.cpp                                                  */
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
 * @file test_peer_members.cpp
 * @brief Tests the members of a device for the memory of other devices.
 * @author Mustafa Garip
 * @see tests/extension/peer_memory/README.md
 */

#include <SushiSYCL/peer_memory/peer_members.hpp>

#include <gtest/gtest.h>

#include "extension/thrown_code.hpp"

using sycl::ext::oneapi::peer_access;

static_assert(SYCL_EXT_ONEAPI_PEER_ACCESS == 1);

TEST(Medium_PeerMembers, SayThatADeviceIsNoPeerOfItself)
{
    const sycl::device device;
    EXPECT_FALSE(device.ext_oneapi_can_access_peer(device));
    EXPECT_FALSE(device.ext_oneapi_can_access_peer(device, peer_access::atomics_supported));
}

TEST(Medium_PeerMembers, RefuseWhatADeviceCannotOpenAndWhatIsNotOpen)
{
    const sycl::device device;
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      device.ext_oneapi_enable_peer_access(device);
                  }),
              sycl::errc::feature_not_supported);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      device.ext_oneapi_disable_peer_access(device);
                  }),
              sycl::errc::invalid);
}
