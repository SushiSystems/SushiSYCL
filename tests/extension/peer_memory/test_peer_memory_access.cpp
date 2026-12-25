/**************************************************************************/
/* test_peer_memory_access.cpp                                            */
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
 * @file test_peer_memory_access.cpp
 * @brief Tests how two devices of a backend open their memory to each other.
 * @author Mustafa Garip
 * @see tests/extension/peer_memory/README.md
 */

#include <SushiSYCL/peer_memory/peer_memory_access.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/device_info/device_facts.hpp>
#include <SushiSYCL/peer_access/peer_access.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>

#include "extension/offering_device.hpp"
#include "runtime/runtime_root/fake_backend.hpp"

using SushiSYCL::Result;
using SushiSYCL::Status;
using namespace SushiSYCL::Api;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Opens and closes one peer and notes which context it was asked for.
    class OnePeer final : public OwnObject<OnePeer, PeerAccessCapability>
    {
        public:
            Result<bool> can_reach(Context& peer, PeerReach reach) override
            {
                peers.push_back(&peer);
                return reach == PeerReach::Memory;
            }

            Result<bool> enable(Context& peer) override
            {
                peers.push_back(&peer);
                return !std::exchange(is_open, true);
            }

            Result<bool> disable(Context& peer) override
            {
                peers.push_back(&peer);
                return std::exchange(is_open, false);
            }

            std::vector<const Context*> peers; /**< Lists the contexts of the questions. */
            bool is_open = false;              /**< Says whether the peer is open. */
    };

    /// @brief Returns a GPU of @p backend, whose context offers @p peers unless it is null.
    std::unique_ptr<RuntimeDevice> gpu_of(const Backend& backend, std::size_t position,
                                          PeerAccessCapability* peers)
    {
        return std::make_unique<RuntimeDevice>(
            backend, 0, position, DeviceKind::Gpu,
            std::make_unique<OfferingDevice<PeerAccessCapability>>(facts_of(DeviceKind::Gpu, "gpu"),
                                                                   peers));
    }

    /// @brief Holds two GPUs of one backend, the first of which knows peers.
    class Small_PeerMemoryAccess : public ::testing::Test
    {
        protected:
            FakeBackend backend_{"gpus"};
            OnePeer peers_;
            std::unique_ptr<RuntimeDevice> first_ = gpu_of(backend_, 0, &peers_);
            std::unique_ptr<RuntimeDevice> second_ = gpu_of(backend_, 1, nullptr);
            bool answer_ = false;
    };
} // namespace

TEST_F(Small_PeerMemoryAccess, AsksTheDeviceForTheContextOfThePeer)
{
    ASSERT_EQ(can_reach_peer(first_.get(), second_.get(), 0, answer_), Status::Ok);
    EXPECT_TRUE(answer_);
    ASSERT_EQ(can_reach_peer(first_.get(), second_.get(), 1, answer_), Status::Ok);
    EXPECT_FALSE(answer_);
    const Context* const peer = second_->context().value();
    EXPECT_EQ(peers_.peers, (std::vector<const Context*>{peer, peer}));
}

TEST_F(Small_PeerMemoryAccess, TellsWhetherACallChangedSomething)
{
    ASSERT_EQ(open_peer(first_.get(), second_.get(), answer_), Status::Ok);
    EXPECT_TRUE(answer_);
    ASSERT_EQ(open_peer(first_.get(), second_.get(), answer_), Status::Ok);
    EXPECT_FALSE(answer_);
    ASSERT_EQ(close_peer(first_.get(), second_.get(), answer_), Status::Ok);
    EXPECT_TRUE(answer_);
    ASSERT_EQ(close_peer(first_.get(), second_.get(), answer_), Status::Ok);
    EXPECT_FALSE(answer_);
}

TEST_F(Small_PeerMemoryAccess, KnowsNoPeerOnADeviceWithoutTheCapability)
{
    answer_ = true;
    EXPECT_EQ(can_reach_peer(second_.get(), first_.get(), 0, answer_), Status::Ok);
    EXPECT_FALSE(answer_);
    EXPECT_EQ(open_peer(second_.get(), first_.get(), answer_), Status::Unsupported);
    EXPECT_EQ(close_peer(second_.get(), first_.get(), answer_), Status::Ok);
    EXPECT_FALSE(answer_);
}

TEST_F(Small_PeerMemoryAccess, NeverAsksForTheDeviceItselfOrAnotherBackend)
{
    const FakeBackend other_backend("others");
    const std::unique_ptr<RuntimeDevice> other = gpu_of(other_backend, 2, nullptr);
    for (RuntimeDevice* const stranger : {first_.get(), other.get()})
    {
        EXPECT_EQ(can_reach_peer(first_.get(), stranger, 0, answer_), Status::Ok);
        EXPECT_FALSE(answer_);
        EXPECT_EQ(open_peer(first_.get(), stranger, answer_), Status::Unsupported);
    }
    EXPECT_TRUE(peers_.peers.empty());
}
