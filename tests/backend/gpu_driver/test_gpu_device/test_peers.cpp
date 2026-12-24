/**************************************************************************/
/* test_peers.cpp                                                         */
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
 * @file test_peers.cpp
 * @brief Tests the access of one GPU to the memory of another.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include <SushiSYCL/peer_access/peer_access.hpp>

#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    using Calls = std::vector<std::string>;

    /// @brief Opens two devices for each test.
    class Small_GpuPeers : public testing::Test
    {
        protected:
            DriverRecord record_;
            DriverRecord peer_record_;
            std::unique_ptr<Context> context_ = open_recorded(record_);
            std::unique_ptr<Context> peer_ = open_recorded(peer_record_);
            PeerAccessCapability* peers_ = context_->capability<PeerAccessCapability>();
    };
} // namespace

TEST_F(Small_GpuPeers, AnswersForEachKindOfAccess)
{
    EXPECT_TRUE(peers_->can_reach(*peer_, PeerReach::Memory).value());
    EXPECT_FALSE(peers_->can_reach(*peer_, PeerReach::Atomics).value());
}

TEST_F(Small_GpuPeers, OpensAndClosesEachPeerOnce)
{
    EXPECT_FALSE(peers_->disable(*peer_).value());
    EXPECT_TRUE(peers_->enable(*peer_).value());
    EXPECT_FALSE(peers_->enable(*peer_).value());
    EXPECT_TRUE(peers_->disable(*peer_).value());
    EXPECT_FALSE(peers_->disable(*peer_).value());
    EXPECT_EQ(record_.calls, (Calls{"enable_peer", "disable_peer"}));
    EXPECT_EQ(peer_record_.calls, Calls{});
}

TEST_F(Small_GpuPeers, StaysClosedWithoutAWayToThePeer)
{
    record_.reaches_peers = false;
    EXPECT_EQ(peers_->enable(*peer_).status(), Status::Unsupported);
    EXPECT_FALSE(peers_->disable(*peer_).value());
    EXPECT_EQ(record_.calls, Calls{});
}

TEST_F(Small_GpuPeers, StaysClosedWhenTheDriverRefuses)
{
    record_.failures["enable_peer"] = Status::BackendFailure;
    EXPECT_EQ(peers_->enable(*peer_).status(), Status::BackendFailure);
    EXPECT_FALSE(peers_->disable(*peer_).value());
}

TEST_F(Small_GpuPeers, ReachesNoDeviceThatOffersNone)
{
    DriverRecord other_record;
    other_record.shares_with_others = false;
    const std::unique_ptr<Context> other = open_recorded(other_record);
    EXPECT_FALSE(peers_->can_reach(*other, PeerReach::Memory).value());
}
