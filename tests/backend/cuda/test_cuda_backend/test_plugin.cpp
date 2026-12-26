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
 * @brief Tests the built plugin on the NVIDIA GPU of the machine.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_backend.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/plugin_loader/plugin_folder.hpp>
#include <SushiSYCL/runtime_root/logged_plugin_report.hpp>
#include <SushiSYCL/runtime_root/runtime.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Writes its place into the array of `unsigned` whose address its object holds.
    constexpr std::string_view K_WRITE_PLACES = R"(
.version 7.0
.target sm_50
.address_size 64
.visible .entry write_places(.param .align 8 .b8 object[8])
{
    .reg .b32 %r<5>;
    .reg .b64 %rd<5>;
    ld.param.u64 %rd1, [object];
    cvta.to.global.u64 %rd2, %rd1;
    mov.u32 %r1, %tid.x;
    mov.u32 %r2, %ctaid.x;
    mov.u32 %r3, %ntid.x;
    mad.lo.s32 %r4, %r2, %r3, %r1;
    mul.wide.u32 %rd3, %r4, 4;
    add.s64 %rd4, %rd2, %rd3;
    st.global.u32 [%rd4], %r4;
    ret;
}
)";

    /// @brief Holds the first NVIDIA GPU of the machine for each test, or skips it.
    class Large_CudaPlugin : public testing::Test
    {
        protected:
            void SetUp() override
            {
                const std::vector<Platform> platforms =
                    SushiSYCL::CudaBackend::CudaBackend(SushiSYCL::CudaBackend::load_cuda_api)
                        .find_platforms();
                if (platforms.empty())
                {
                    GTEST_SKIP() << "this machine has no NVIDIA GPU with a driver";
                }
                context_ = platforms[0].devices[0]->open_context().value();
                stream_ = context_->create_stream().value();
            }

            std::unique_ptr<Context> context_;
            std::unique_ptr<Stream> stream_;
    };
} // namespace

TEST_F(Large_CudaPlugin, IsLoadedByTheRuntime)
{
    Runtime runtime(
        std::make_unique<PluginFolder>(SY_PLUGIN_FOLDER, std::make_unique<LoggedPluginReport>()),
        "cuda");
    const auto device = runtime.default_device();
    ASSERT_TRUE(device);
    EXPECT_EQ(device.value()->backend().number(), SushiSYCL::CudaBackend::CudaBackend::K_NUMBER);
}

TEST_F(Large_CudaPlugin, RunsAKernelFromPtx)
{
    // The payload counts the bytes before the zero that ends the text.
    const SushiSYCL::DeviceImage::Image image{
        false,
        {{"nvidia_gpu_sm_50",
          {"write_places"},
          {{{'P', 'T', 'X', ' '}, std::as_bytes(std::span(K_WRITE_PLACES))}}}}};
    const std::vector<const SushiSYCL::DeviceImage::Image*> images{&image};
    const auto kernel = context_->kernels().load({"write_places", nullptr, images});
    ASSERT_TRUE(kernel);

    constexpr std::uint32_t K_COUNT = 1024;
    auto* const places = static_cast<std::uint32_t*>(
        context_->memory()
            .allocate(MemoryKind::Shared, K_COUNT * sizeof(std::uint32_t), 0)
            .value());
    KernelLaunch launch;
    launch.kernel = kernel.value();
    launch.argument = &places;
    launch.argument_size = sizeof places;
    launch.argument_alignment = alignof(std::uint32_t*);
    launch.global_range = {1, 1, K_COUNT};
    launch.local_range = {1, 1, 64};
    ASSERT_EQ(stream_->launch(launch), Status::Ok);
    ASSERT_EQ(stream_->synchronise(), Status::Ok);
    EXPECT_EQ(places[0], 0U);
    EXPECT_EQ(places[K_COUNT - 1], K_COUNT - 1);
    EXPECT_EQ(context_->memory().release(places), Status::Ok);
}

TEST_F(Large_CudaPlugin, CopiesFromTheHostToTheDeviceAndBack)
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

TEST_F(Large_CudaPlugin, TellsWhenAMarkerWasReachedOnTheClockOfTheHost)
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
