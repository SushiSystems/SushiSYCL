/**************************************************************************/
/* test_runtime_device.cpp                                                */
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
 * @file test_runtime_device.cpp
 * @brief Tests when a device's context is opened.
 * @author Mustafa Garip
 * @see tests/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/runtime_device.hpp>

#include <gtest/gtest.h>

#include <deque>
#include <memory>
#include <utility>

#include <SushiLog/log/log_capture.hpp>

#include "fake_backend.hpp"

using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::RecordingContext;
using SushiSYCL::Runtime::DeviceKind;
using SushiSYCL::Runtime::RuntimeDevice;

namespace
{
    /// @brief Returns a CPU that refuses to open once for each of @p refusals.
    std::unique_ptr<FakeDevice> cpu_refusing(std::deque<Status> refusals)
    {
        return std::make_unique<FakeDevice>(facts_of(DeviceKind::Cpu, "cpu"), std::move(refusals));
    }
} // namespace

TEST(Small_RuntimeDevice, GivesTheSameContextToEveryCaller)
{
    const FakeBackend backend("host");
    RuntimeDevice device(backend, 0, 0, DeviceKind::Cpu, cpu_refusing({}));
    const auto first = device.context();
    ASSERT_TRUE(first);
    EXPECT_EQ(device.context().value(), first.value());
}

TEST(Small_RuntimeDevice, OpensAtTheNextCallAfterARefusal)
{
    const SushiLog::LogCapture capture;
    const FakeBackend backend("host");
    RuntimeDevice device(backend, 0, 0, DeviceKind::Cpu, cpu_refusing({Status::OutOfHostMemory}));
    EXPECT_EQ(device.context().status(), Status::OutOfHostMemory);
    EXPECT_EQ(capture.records().size(), 1U);
    EXPECT_TRUE(device.context());
}

TEST(Small_RuntimeDevice, GivesTheSameMemoryToEveryCaller)
{
    const FakeBackend backend("host");
    RuntimeDevice device(backend, 0, 0, DeviceKind::Cpu, cpu_refusing({}));
    const auto first = device.memory();
    ASSERT_TRUE(first);
    EXPECT_EQ(device.memory().value(), first.value());
}

TEST(Small_RuntimeDevice, HasNeitherMemoryNorAQueueWithoutAContext)
{
    const SushiLog::LogCapture capture;
    const FakeBackend backend("host");
    RuntimeDevice device(backend, 0, 0, DeviceKind::Cpu,
                         cpu_refusing({Status::OutOfHostMemory, Status::NoDevice}));
    EXPECT_EQ(device.memory().status(), Status::OutOfHostMemory);
    EXPECT_EQ(device.create_queue(SushiSYCL::Runtime::MarkerTiming::Untimed).status(),
              Status::NoDevice);
}

TEST(Small_RuntimeDevice, CreatesQueuesUntilItsBackendRefuses)
{
    const FakeBackend backend("host");
    RuntimeDevice device(backend, 0, 0, DeviceKind::Cpu, cpu_refusing({}));
    EXPECT_TRUE(device.create_queue(SushiSYCL::Runtime::MarkerTiming::Untimed));
    auto& context = static_cast<RecordingContext&>(*device.context().value());
    context.recording().stream_creation = Status::OutOfHostMemory;
    EXPECT_EQ(device.create_queue(SushiSYCL::Runtime::MarkerTiming::Untimed).status(),
              Status::OutOfHostMemory);
}
