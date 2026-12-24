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
 * @brief Tests which calls of a GPU's driver the commands of a stream make.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_device.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include "recorded_image.hpp"
#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    using Calls = std::vector<std::string>;

    /// @brief Holds an open context with one stream and one kernel, whose set-up calls are
    /// forgotten.
    struct OpenStream
    {
            /// @brief Opens the context over @p record.
            explicit OpenStream(DriverRecord& record)
                : context(open_recorded(record)), stream(context->create_stream().value())
            {
                const std::vector<const SushiSYCL::DeviceImage::Image*> images{&image};
                kernel = context->kernels().load({"kernel", nullptr, images}).value();
                record.calls.clear();
            }

            std::vector<std::string_view> codes{"code"};
            SushiSYCL::DeviceImage::Image image = image_of(codes);
            std::unique_ptr<Context> context;
            std::unique_ptr<Stream> stream;
            KernelHandle kernel = nullptr;
    };

    /// @brief Returns a launch of @p kernel with an `int` as its object.
    KernelLaunch launch_of(KernelHandle kernel, std::array<std::uint64_t, 3> global,
                           std::array<std::uint64_t, 3> local = {})
    {
        static constexpr int K_ARGUMENT = 5;
        KernelLaunch launch;
        launch.kernel = kernel;
        launch.argument = &K_ARGUMENT;
        launch.argument_size = sizeof K_ARGUMENT;
        launch.argument_alignment = alignof(int);
        launch.global_range = global;
        launch.local_range = local;
        return launch;
    }
} // namespace

TEST(Small_GpuStream, LaunchesTheGroupsWithTheKernelObjectAndItsLocalMemory)
{
    DriverRecord record;
    OpenStream open(record);
    KernelLaunch launch = launch_of(open.kernel, {2, 4, 64}, {1, 2, 32});
    launch.dynamic_local_size = 128;
    ASSERT_EQ(open.stream->launch(launch), Status::Ok);
    EXPECT_EQ(record.launch.counts, (std::array<std::uint32_t, 3>{2, 2, 2}));
    EXPECT_EQ(record.launch.sizes, (std::array<std::uint32_t, 3>{1, 2, 32}));
    EXPECT_EQ(record.launch.argument, launch.argument);
    EXPECT_EQ(record.launch.argument_size, sizeof(int));
    EXPECT_EQ(record.launch.dynamic_local_size, 128U);
}

TEST(Small_GpuStream, MakesNoCallForARangeWithoutItems)
{
    DriverRecord record;
    OpenStream open(record);
    EXPECT_EQ(open.stream->launch(launch_of(open.kernel, {1, 1, 0})), Status::Ok);
    EXPECT_EQ(record.calls, Calls{});
}

TEST(Small_GpuStream, LaunchesTooManyGroupsOfASlowDimensionInTheLastOne)
{
    DriverRecord record;
    OpenStream open(record);
    // The recording driver takes 8 groups in the second dimension, and these are 9.
    ASSERT_EQ(open.stream->launch(launch_of(open.kernel, {2, 18, 12}, {1, 2, 4})), Status::Ok);
    EXPECT_EQ(record.launch.counts, (std::array<std::uint32_t, 3>{1, 1, 54}));
    EXPECT_EQ(record.launch.sizes, (std::array<std::uint32_t, 3>{1, 2, 4}));
}

TEST(Small_GpuStream, RefusesMoreGroupsThanTheDriverTakes)
{
    DriverRecord record;
    OpenStream open(record);
    const SushiLog::LogCapture capture;
    // The recording driver takes 1,000 groups, and these are 1,001.
    EXPECT_EQ(open.stream->launch(launch_of(open.kernel, {1, 1, 1001}, {1, 1, 1})),
              Status::Unsupported);
    EXPECT_EQ(record.calls, Calls{});
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_GpuStream, RefusesAKernelObjectOfAnotherSizeThanTheKernelTakes)
{
    DriverRecord record;
    record.argument_size = 12;
    OpenStream open(record);
    const SushiLog::LogCapture capture;
    EXPECT_EQ(open.stream->launch(launch_of(open.kernel, {1, 1, 1})), Status::BackendFailure);
    EXPECT_EQ(record.calls, Calls{});
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_GpuStream, CopiesAndSetsWithOneCallAndNothingWithNone)
{
    DriverRecord record;
    OpenStream open(record);
    std::array<std::uint32_t, 4> from{};
    std::array<std::uint32_t, 4> to{};
    EXPECT_EQ(open.stream->copy(to.data(), from.data(), sizeof from), Status::Ok);
    EXPECT_EQ(open.stream->copy(to.data(), from.data(), 0), Status::Ok);
    EXPECT_EQ(open.stream->set(to.data(), {7, 4}, 4), Status::Ok);
    EXPECT_EQ(open.stream->set(to.data(), {7, 4}, 0), Status::Ok);
    EXPECT_EQ(record.calls, (Calls{"copy 16", "set 4x4"}));
}

TEST(Small_GpuStream, CopiesASliceOfRowsWithOneCall)
{
    DriverRecord record;
    OpenStream open(record);
    std::array<std::byte, 64> from{};
    std::array<std::byte, 64> to{};
    StridedCopy copy;
    copy.destination = to.data();
    copy.source = from.data();
    copy.row_size = 4;
    copy.row_count = 3;
    copy.slice_count = 2;
    copy.destination_row_stride = 8;
    copy.destination_slice_stride = 32;
    copy.source_row_stride = 4;
    copy.source_slice_stride = 12;
    EXPECT_EQ(open.stream->copy_strided(copy), Status::Ok);
    EXPECT_EQ(record.calls, (Calls{"copy_rows 3x4", "copy_rows 3x4"}));
    EXPECT_EQ(record.rows.destination, to.data() + 32);
    EXPECT_EQ(record.rows.source, from.data() + 12);
}

TEST(Small_GpuStream, JoinsRowsThatLieSideBySide)
{
    DriverRecord record;
    OpenStream open(record);
    std::array<std::byte, 64> from{};
    std::array<std::byte, 64> to{};
    StridedCopy copy;
    copy.destination = to.data();
    copy.source = from.data();
    copy.row_size = 4;
    copy.row_count = 3;
    copy.slice_count = 2;
    copy.destination_row_stride = 4;
    copy.destination_slice_stride = 32;
    copy.source_row_stride = 4;
    copy.source_slice_stride = 16;
    EXPECT_EQ(open.stream->copy_strided(copy), Status::Ok);
    EXPECT_EQ(record.calls, (Calls{"copy_rows 2x12"}));
    EXPECT_EQ(record.rows.destination_stride, 32U);
    EXPECT_EQ(record.rows.source_stride, 16U);
}

TEST(Small_GpuStream, CopiesRowsFurtherApartThanTheDriverTakesOneByOne)
{
    DriverRecord record;
    OpenStream open(record);
    std::array<std::byte, 8> memory{};
    StridedCopy copy;
    copy.destination = memory.data();
    copy.source = memory.data();
    copy.row_size = 4;
    copy.slice_count = 2;
    copy.destination_slice_stride = std::size_t{3} << 30;
    copy.source_slice_stride = 4;
    EXPECT_EQ(open.stream->copy_strided(copy), Status::Ok);
    EXPECT_EQ(record.calls, (Calls{"copy 4", "copy 4"}));
}

TEST(Small_GpuStream, StopsAStridedCopyAtTheFirstFailure)
{
    DriverRecord record;
    OpenStream open(record);
    record.failures["copy_rows"] = Status::DeviceLost;
    std::array<std::byte, 64> memory{};
    StridedCopy copy{memory.data(), memory.data(), 4, 2, 2, 8, 32, 8, 32};
    EXPECT_EQ(open.stream->copy_strided(copy), Status::DeviceLost);
    EXPECT_EQ(record.calls, (Calls{"copy_rows 2x4"}));
}

TEST(Small_GpuStream, WaitsForItsCommandsBeforeItGoes)
{
    DriverRecord record;
    OpenStream open(record);
    open.stream.reset();
    EXPECT_EQ(record.calls, (Calls{"synchronise", "destroy_stream"}));
}
