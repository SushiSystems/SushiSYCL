/**************************************************************************/
/* test_calls.cpp                                                         */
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
 * @file test_calls.cpp
 * @brief Tests what the HIP backend tells HIP, over a runtime that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_driver.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/external_resources/external_resource_queries.hpp>
#include <SushiSYCL/hip/hip_backend.hpp>

#include "fake_hip.hpp"

using namespace SushiSYCL::HipBackend;
using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::PeerReach;

namespace
{
    /// @brief Opens a device of the fake runtime for each test.
    class Small_HipDriver : public testing::Test
    {
        protected:
            std::shared_ptr<const HipApi> api_ = fake_hip();
            GpuDriver driver_ = open_hip_driver(api_, 0).value();
            StreamHandle stream_{};
    };
} // namespace

TEST_F(Small_HipDriver, EndsTheOptionsOfALaunchWithHipsOwnWord)
{
    const std::array<std::byte, 2> argument{std::byte{1}, std::byte{2}};
    GridLaunch launch;
    launch.argument = argument.data();
    launch.argument_size = argument.size();
    ASSERT_EQ(driver_.streams->launch(stream_, launch), Status::Ok);
    EXPECT_EQ(hip_record().argument, std::vector<std::byte>(argument.begin(), argument.end()));
    // HIP_LAUNCH_PARAM_END is 3, where CUDA's word is 0.
    EXPECT_EQ(hip_record().launch_end, 3U);
}

TEST_F(Small_HipDriver, EntersItsDeviceOnlyWhenAnotherIsCurrent)
{
    hip_record().calls.clear();
    ASSERT_TRUE(driver_.streams->create_stream());
    EXPECT_EQ(hip_record().calls_of("set_device"), 0U);
    hip_record().current = 1;
    ASSERT_TRUE(driver_.streams->create_stream());
    EXPECT_EQ(hip_record().calls_of("set_device"), 1U);
    EXPECT_EQ(hip_record().current, 0);
}

TEST_F(Small_HipDriver, CopiesRowsWithBothPitches)
{
    std::array<std::byte, 8> from{};
    std::array<std::byte, 8> to{};
    ASSERT_EQ(driver_.streams->copy_rows(stream_, {to.data(), 4, from.data(), 2, 1, 2}),
              Status::Ok);
    EXPECT_EQ(hip_record().rows, (std::array<std::size_t, 4>{4, 2, 1, 2}));
}

TEST_F(Small_HipDriver, OpensNoDeviceHipRefuses)
{
    hip_record().failures["set_device"] = 101;
    const SushiLog::LogCapture capture;
    EXPECT_FALSE(open_hip_driver(api_, 3));
}

TEST_F(Small_HipDriver, OpensTheMemoryOfAnotherDevice)
{
    hip_record().gpus.emplace_back("gfx1036");
    const GpuDriver other = open_hip_driver(api_, 1).value();
    PeerCalls& peers = *driver_.peers;
    EXPECT_TRUE(peers.can_reach(other.peers->device(), PeerReach::Memory).value());
    EXPECT_TRUE(peers.can_reach(other.peers->device(), PeerReach::Atomics).value());
    EXPECT_EQ(peers.enable(other.peers->device()), Status::Ok);
    EXPECT_EQ(hip_record().peer, 1);
    EXPECT_EQ(peers.disable(other.peers->device()), Status::Ok);
    EXPECT_EQ(hip_record().calls_of("disable_peer_access"), 1U);
}

TEST_F(Small_HipDriver, ImportsSemaphoresExactlyWhereItsDeviceListsThem)
{
    SushiSYCL::HipBackend::HipBackend backend(
        [api = api_]
        {
            return LoadedHipApi{api, {}};
        });
    const std::vector<SushiSYCL::Runtime::Platform> platforms = backend.find_platforms();

    const auto kinds = SushiSYCL::Runtime::ask(
        *platforms.at(0).devices.at(0), SushiSYCL::Runtime::K_EXTERNAL_SEMAPHORE_KINDS);
    EXPECT_EQ(driver_.external_semaphores != nullptr, kinds.has_value() && !kinds.value().empty());
}
