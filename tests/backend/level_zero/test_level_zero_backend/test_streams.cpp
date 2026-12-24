/**************************************************************************/
/* test_streams.cpp                                                       */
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
 * @file test_streams.cpp
 * @brief Tests which calls of Level Zero the commands of a stream make.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_backend.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

#include <SushiLog/log/log_capture.hpp>
#include <SushiSYCL/group_progress/cooperative_launch.hpp>

#include "fake_level_zero.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;
using SushiSYCL::DeviceImage::Image;

namespace
{
    constexpr std::string_view K_CODE = "SPIR-V";

    /// @brief Opens the fake GPU with one stream for each test.
    class Small_LevelZeroStream : public testing::Test
    {
        protected:
            /// @brief Loads the kernel of an image for `spir64`.
            SushiSYCL::Result<KernelHandle> load()
            {
                return context_->kernels().load({"kernel", nullptr, images_});
            }

            /// @brief Returns a launch of @p kernel in six groups with an `int` as its object.
            static KernelLaunch launch_of(KernelHandle kernel)
            {
                static constexpr int K_ARGUMENT = 5;
                KernelLaunch launch;
                launch.kernel = kernel;
                launch.argument = &K_ARGUMENT;
                launch.argument_size = sizeof K_ARGUMENT;
                launch.global_range = {1, 4, 96};
                launch.local_range = {1, 2, 32};
                return launch;
            }

            std::unique_ptr<Context> context_ = open_fake_level_zero();
            std::unique_ptr<Stream> stream_ = context_->create_stream().value();
            Image image_{false,
                         {{"spir64",
                           {"kernel"},
                           {{{'S', 'P', 'R', 'V'}, std::as_bytes(std::span(K_CODE))}}}}};
            std::vector<const Image*> images_{&image_};
    };
} // namespace

TEST_F(Small_LevelZeroStream, RunsInOrderOnTheEnginesThatCompute)
{
    EXPECT_EQ(level_zero_record().queue.ordinal, 1U);
    EXPECT_EQ(level_zero_record().queue.flags, SushiSYCL::LevelZeroBackend::K_QUEUE_IN_ORDER);
}

TEST_F(Small_LevelZeroStream, NamesTheDimensionThatVariesFastestFirst)
{
    ASSERT_EQ(stream_->launch(launch_of(load().value())), Status::Ok);
    EXPECT_EQ(level_zero_record().group_size, (std::array<std::uint32_t, 3>{32, 2, 1}));
    EXPECT_EQ(level_zero_record().group_count, (std::array<std::uint32_t, 3>{3, 2, 1}));
}

TEST_F(Small_LevelZeroStream, GivesLocalMemoryToAKernelThatTakesIt)
{
    ASSERT_EQ(stream_->launch(launch_of(load().value())), Status::Ok);
    EXPECT_EQ(level_zero_record().arguments,
              (std::map<std::uint32_t, std::size_t>{{0, sizeof(int)}}));
    context_->kernels().release(image_);

    level_zero_record().argument_count = 2;
    KernelLaunch launch = launch_of(load().value());
    launch.dynamic_local_size = 256;
    ASSERT_EQ(stream_->launch(launch), Status::Ok);
    EXPECT_EQ(level_zero_record().arguments.at(1), 256U);
    launch.dynamic_local_size = 0;
    ASSERT_EQ(stream_->launch(launch), Status::Ok);
    EXPECT_EQ(level_zero_record().arguments.at(1), 1U);
}

TEST_F(Small_LevelZeroStream, AsksTheDriverHowAKernelRuns)
{
    const auto facts = context_->kernels().describe(load().value());
    ASSERT_TRUE(facts);
    EXPECT_EQ(facts.value().largest_group, 512U);
    EXPECT_EQ(facts.value().group_multiple, 16U);
    EXPECT_EQ(facts.value().largest_sub_group, 32U);
    EXPECT_EQ(facts.value().private_bytes, 48U);
}

TEST_F(Small_LevelZeroStream, CopiesRowsAsOneRegion)
{
    std::array<std::byte, 64> memory{};
    const StridedCopy copy{memory.data(), memory.data() + 32, 4, 3, 1, 8, 24, 6, 18};
    ASSERT_EQ(stream_->copy_strided(copy), Status::Ok);
    EXPECT_EQ(level_zero_record().region.width, 4U);
    EXPECT_EQ(level_zero_record().region.height, 3U);
    EXPECT_EQ(level_zero_record().pitches, (std::array<std::uint32_t, 2>{8, 6}));
}

TEST_F(Small_LevelZeroStream, CountsTheBytesOfASet)
{
    std::array<std::uint32_t, 8> memory{};
    ASSERT_EQ(stream_->set(memory.data(), {7, 4}, 8), Status::Ok);
    EXPECT_EQ(level_zero_record().fill_bytes, sizeof memory);
}

TEST_F(Small_LevelZeroStream, LogsWhyTheDriverRefusesCode)
{
    level_zero_record().failures["module_create"] = 0x70000004;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(load().status(), Status::Unsupported);
    ASSERT_FALSE(capture.records().empty());
    EXPECT_NE(capture.records()[0].message.find("double is not supported"), std::string::npos);
    EXPECT_EQ(level_zero_calls_of("log_destroy"), 1U);
}

TEST_F(Small_LevelZeroStream, DestroysAKernelBeforeItsModule)
{
    ASSERT_TRUE(load());
    level_zero_record().calls.clear();
    context_->kernels().release(image_);
    EXPECT_EQ(level_zero_record().calls,
              (std::vector<std::string>{"kernel_destroy", "module_destroy"}));
}

TEST_F(Small_LevelZeroStream, TellsAnAllocationAboveTheLimitAsMissingMemory)
{
    level_zero_record().failures["mem_alloc_device"] = 0x78000009;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(context_->memory().allocate(MemoryKind::Device, 1 << 20, 0).status(),
              Status::OutOfDeviceMemory);
}

TEST_F(Small_LevelZeroStream, LaunchesGroupsTogetherWhereItsEnginesCan)
{
    auto* const cooperation = context_->capability<CooperativeLaunchCapability>();
    ASSERT_NE(cooperation, nullptr);
    const KernelLaunch launch = launch_of(load().value());
    // The size of the groups has to be set before the driver is asked.
    EXPECT_EQ(cooperation->most_groups(launch).value(), 16U);
    ASSERT_EQ(cooperation->launch(*stream_, launch), Status::Ok);
    EXPECT_EQ(level_zero_record().calls.back(), "list_launch_cooperative");
    EXPECT_EQ(level_zero_record().group_count, (std::array<std::uint32_t, 3>{3, 2, 1}));
}

TEST(Small_LevelZeroCooperation, IsAbsentWhereTheEnginesCannot)
{
    SushiSYCL::LevelZeroBackend::LevelZeroBackend backend = fake_level_zero_backend();
    level_zero_record().launches_together = false;
    const std::unique_ptr<Context> context =
        backend.find_platforms().at(0).devices.at(0)->open_context().value();
    EXPECT_EQ(context->capability<CooperativeLaunchCapability>(), nullptr);
}
