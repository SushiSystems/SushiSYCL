/**************************************************************************/
/* test_driver_peers.cpp                                                  */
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
 * @file test_driver_peers.cpp
 * @brief Tests the access to the memory of another device.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_peers.hpp>

#include <gtest/gtest.h>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::GpuBackend::PeerCalls;
using SushiSYCL::Runtime::PeerReach;

TEST_F(Small_CudaInterface, PeerIsNamedByItsContext)
{
    const auto other =
        SushiSYCL::CudaInterface::shared_parts<FakeVendor>(FakeDevice::open(api_, 1).value());
    PeerCalls& peers = *driver_.peers;

    EXPECT_TRUE(peers.can_reach(other.peers->device(), PeerReach::Memory).value());
    EXPECT_TRUE(peers.can_reach(other.peers->device(), PeerReach::Atomics).value());
    EXPECT_EQ(peers.enable(other.peers->device()), Status::Ok);
    EXPECT_EQ(fake_record().peer, 1);
    EXPECT_EQ(peers.disable(other.peers->device()), Status::Ok);
    EXPECT_EQ(fake_record().calls_of("disable_peer_access"), 1U);
}

TEST_F(Small_CudaInterface, PeerWithoutALinkIsNotReached)
{
    const auto other =
        SushiSYCL::CudaInterface::shared_parts<FakeVendor>(FakeDevice::open(api_, 1).value());
    fake_record().reaches_peers = false;

    EXPECT_FALSE(driver_.peers->can_reach(other.peers->device(), PeerReach::Memory).value());
}
