/**************************************************************************/
/* test_plugin.cpp                                                        */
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
 * @file test_plugin.cpp
 * @brief Tests the built plugin on the Intel GPU of the machine.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_backend.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/plugin_loader/plugin_folder.hpp>
#include <SushiSYCL/runtime_root/logged_plugin_report.hpp>
#include <SushiSYCL/runtime_root/runtime.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Holds the first Intel GPU of the machine for each test, or skips it.
    class Large_LevelZeroPlugin : public testing::Test
    {
        protected:
            void SetUp() override
            {
                const std::vector<Platform> platforms =
                    SushiSYCL::LevelZeroBackend::LevelZeroBackend(
                        SushiSYCL::LevelZeroBackend::load_level_zero_api)
                        .find_platforms();
                if (platforms.empty())
                {
                    GTEST_SKIP() << "this machine has no Intel GPU with Level Zero 1.7";
                }
                context_ = platforms[0].devices[0]->open_context().value();
                stream_ = context_->create_stream().value();
            }

            std::unique_ptr<Context> context_;
            std::unique_ptr<Stream> stream_;
    };
} // namespace

TEST_F(Large_LevelZeroPlugin, IsLoadedByTheRuntime)
{
    Runtime runtime(
        std::make_unique<PluginFolder>(SY_PLUGIN_FOLDER, std::make_unique<LoggedPluginReport>()),
        "level_zero");
    const auto device = runtime.default_device();
    ASSERT_TRUE(device);
    EXPECT_EQ(device.value()->backend().number(),
              SushiSYCL::LevelZeroBackend::LevelZeroBackend::K_NUMBER);
}

TEST_F(Large_LevelZeroPlugin, CopiesFromTheHostToTheDeviceAndBack)
{
    std::vector<std::uint32_t> from(4096, 7);
    std::vector<std::uint32_t> to(4096, 0);
    const std::size_t size = from.size() * sizeof(std::uint32_t);
    auto* const memory = static_cast<std::uint32_t*>(
        context_->memory().allocate(MemoryKind::Device, size, 0).value());
    ASSERT_EQ(stream_->copy(memory, from.data(), size), Status::Ok);
    ASSERT_EQ(stream_->set(memory + 1, {9, 4}, 1), Status::Ok);
    ASSERT_EQ(stream_->copy(to.data(), memory, size), Status::Ok);
    ASSERT_EQ(stream_->synchronise(), Status::Ok);
    EXPECT_EQ(to[0], 7U);
    EXPECT_EQ(to[1], 9U);
    EXPECT_EQ(to[4095], 7U);
    EXPECT_EQ(context_->memory().release(memory), Status::Ok);
}

TEST_F(Large_LevelZeroPlugin, TellsWhenAMarkerWasReachedOnTheClockOfTheHost)
{
    const std::unique_ptr<Marker> marker = context_->create_marker(MarkerTiming::Timed).value();
    const auto before = std::chrono::steady_clock::now();
    ASSERT_EQ(stream_->record(*marker), Status::Ok);
    ASSERT_EQ(marker->wait(), Status::Ok);
    const auto after = std::chrono::steady_clock::now();
    const auto reached = marker->reached_at().value();
    // The reference event is a call old when the driver reaches it.
    constexpr std::chrono::milliseconds K_SLACK{1};
    EXPECT_GE(reached, before - K_SLACK);
    EXPECT_LE(reached, after + K_SLACK);
}
