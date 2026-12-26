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
 * @brief Tests the built plugin as the runtime uses it.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>

#include <SushiSYCL/plugin_loader/plugin_folder.hpp>
#include <SushiSYCL/runtime_root/logged_plugin_report.hpp>
#include <SushiSYCL/runtime_root/runtime.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

#include "host_launch.hpp"

using SushiSYCL::Status;

TEST(Medium_HostPlugin, RunsAKernelOfTheProgramThroughTheRuntime)
{
    SushiSYCL::Runtime::Runtime runtime(
        std::make_unique<SushiSYCL::Runtime::PluginFolder>(
            SY_PLUGIN_FOLDER, std::make_unique<SushiSYCL::Runtime::LoggedPluginReport>()),
        "host");
    const auto device = runtime.default_device();
    ASSERT_TRUE(device);
    EXPECT_EQ(device.value()->backend().number(), SushiSYCL::HostBackend::HostBackend::K_NUMBER);

    SushiSYCL::Runtime::UsmHeap& memory = *device.value()->memory().value();
    const auto queue =
        device.value()->create_queue(SushiSYCL::Runtime::MarkerTiming::Untimed).value();
    auto* const numbers = static_cast<std::uint64_t*>(
        memory.allocate(SushiSYCL::Runtime::MemoryKind::Shared, 1000 * sizeof(std::uint64_t), 0)
            .value());
    const auto square = [numbers](std::uint64_t, std::uint64_t, std::uint64_t index)
    {
        numbers[index] = index * index;
    };
    const SushiSYCL::Runtime::KernelLaunch launch = launch_of(square, {1, 1, 1000});
    ASSERT_EQ(queue->issue(SushiSYCL::Runtime::LaunchCommand{launch}), Status::Ok);
    ASSERT_EQ(queue->finish(), Status::Ok);
    EXPECT_EQ(numbers[0], 0U);
    EXPECT_EQ(numbers[999], 998001U);
    EXPECT_EQ(memory.release(numbers), Status::Ok);
}

TEST(Medium_HostPlugin, IsAnotherBackendThanTheSameCodeInTheProgram)
{
    SushiSYCL::Runtime::Runtime runtime(
        std::make_unique<SushiSYCL::Runtime::PluginFolder>(
            SY_PLUGIN_FOLDER, std::make_unique<SushiSYCL::Runtime::LoggedPluginReport>()),
        "host");
    SushiSYCL::Runtime::Context& plugin = *runtime.default_device().value()->context().value();
    const auto foreign = plugin.create_marker(SushiSYCL::Runtime::MarkerTiming::Untimed).value();
    const auto context = open_host(1);
    const auto stream = context->create_stream().value();
    EXPECT_EQ(stream->wait_for(*foreign), Status::ForeignObject);
}
