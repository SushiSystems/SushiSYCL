/**************************************************************************/
/* test_recording_context.cpp                                             */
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
 * @file test_recording_context.cpp
 * @brief Tests that a context hands out what its recording allows.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_context.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string_view>
#include <thread>

using namespace SushiSYCL::RecordingBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::MarkerTiming;
using SushiSYCL::Runtime::MemoryKind;

namespace
{
    /// @brief Is a feature a test offers.
    class SomeCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "some";

            virtual ~SomeCapability() = default;
    };
} // namespace

TEST(Small_RecordingContext, SharesItsRecordingWithItsStreamsAndMarkers)
{
    RecordingContext context;
    const auto stream = context.create_stream().value();
    const auto marker = context.create_marker(MarkerTiming::Untimed).value();
    EXPECT_EQ(stream->record(*marker), Status::Ok);
    EXPECT_EQ(context.recording().calls.size(), 1U);
    EXPECT_EQ(context.recording().markers, 1);
}

TEST(Small_RecordingContext, RefusesStreamsAndMarkersAsTold)
{
    RecordingContext context;
    context.recording().stream_creation = Status::OutOfDeviceMemory;
    context.recording().marker_creation = Status::OutOfHostMemory;
    EXPECT_EQ(context.create_stream().status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(context.create_marker(MarkerTiming::Timed).status(), Status::OutOfHostMemory);
}

TEST(Small_RecordingContext, HasACapabilityOnceItIsOffered)
{
    RecordingContext context;
    EXPECT_EQ(context.capability<SomeCapability>(), nullptr);
    SomeCapability some;
    context.offer<SomeCapability>(some);
    EXPECT_EQ(context.capability<SomeCapability>(), &some);
}

TEST(Small_RecordingContext, FindsKernelsThroughTheLoaderItIsGiven)
{
    RecordingContext context;
    const SushiSYCL::DeviceImage::Image image;
    const SushiSYCL::DeviceImage::Image* const images[] = {&image};
    EXPECT_EQ(context.kernels().load({"fill", nullptr, images}).value(), &image);
    SushiSYCL::RecordingBackend::Recording other;
    other.kernels = {Status::OutOfDeviceMemory};
    SushiSYCL::RecordingBackend::RecordingModuleCache loader(other);
    context.load_with(loader);
    EXPECT_EQ(context.kernels().load({"fill", nullptr, images}).status(),
              Status::OutOfDeviceMemory);
    EXPECT_EQ(other.calls.size(), 1U);
}

TEST(Medium_RecordingContext, TakesCommandsFromAThreadPerStream)
{
    constexpr std::size_t K_COMMANDS = 500;
    RecordingContext context;
    const auto give = [&context]
    {
        const auto stream = context.create_stream().value();
        for (std::size_t command = 0; command < K_COMMANDS; ++command)
        {
            const auto marker = context.create_marker(MarkerTiming::Untimed).value();
            EXPECT_EQ(stream->record(*marker), Status::Ok);
            void* const memory = context.memory().allocate(MemoryKind::Host, 8, 8).value();
            EXPECT_EQ(context.memory().release(memory), Status::Ok);
        }
    };
    std::array<std::thread, 4> threads;
    for (std::thread& thread : threads)
    {
        thread = std::thread(give);
    }
    for (std::thread& thread : threads)
    {
        thread.join();
    }
    EXPECT_EQ(context.recording().calls.size(), threads.size() * K_COMMANDS);
    EXPECT_EQ(context.recording().markers, static_cast<int>(threads.size() * K_COMMANDS));
    EXPECT_EQ(context.memory().live(), 0U);
}
