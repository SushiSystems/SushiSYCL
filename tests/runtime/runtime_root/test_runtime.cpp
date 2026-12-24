/**************************************************************************/
/* test_runtime.cpp                                                       */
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
 * @file test_runtime.cpp
 * @brief Tests the list of devices the runtime makes of its backends.
 * @author Mustafa Garip
 * @see tests/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/runtime.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/device_info/core_queries.hpp>

#include "fake_backend.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::DeviceKind;
using SushiSYCL::Runtime::RuntimeDevice;
using SushiSYCL::Runtime::RuntimePlatform;

namespace
{
    /**
     * @brief Returns a runtime over a `cuda` backend with two platforms, of two GPUs and of one,
     *        and a `host` backend with one CPU.
     */
    std::unique_ptr<SushiSYCL::Runtime::Runtime> runtime_with(std::string filter, int& loads)
    {
        auto cuda = std::make_unique<FakeBackend>("cuda");
        cuda->add_platform(
            "desktop", {facts_of(DeviceKind::Gpu, "first"), facts_of(DeviceKind::Gpu, "second")});
        cuda->add_platform("server", {facts_of(DeviceKind::Gpu, "third")});
        auto host = std::make_unique<FakeBackend>("host");
        host->add_platform("machine", {facts_of(DeviceKind::Cpu, "cpu")});
        auto source = std::make_unique<FakeSource>(loads);
        source->add(std::move(cuda));
        source->add(std::move(host));
        return std::make_unique<SushiSYCL::Runtime::Runtime>(std::move(source), std::move(filter));
    }

    /// @brief Returns the names of the devices of @p runtime in order.
    std::vector<std::string> device_names(SushiSYCL::Runtime::Runtime& runtime)
    {
        std::vector<std::string> names;
        for (const std::unique_ptr<RuntimeDevice>& device : runtime.devices())
        {
            names.push_back(ask(device->device(), SushiSYCL::Runtime::K_DEVICE_NAME).value());
        }
        return names;
    }

    /// @brief Returns the names of the platforms of @p runtime in order.
    std::vector<std::string> platform_names(SushiSYCL::Runtime::Runtime& runtime)
    {
        std::vector<std::string> names;
        for (const RuntimePlatform& platform : runtime.platforms())
        {
            names.push_back(platform.name);
        }
        return names;
    }

    using Names = std::vector<std::string>;
} // namespace

TEST(Small_Runtime, LoadsItsBackendsAtTheFirstRequestAndOnce)
{
    int loads = 0;
    const auto runtime = runtime_with("", loads);
    EXPECT_EQ(loads, 0);
    static_cast<void>(runtime->devices());
    static_cast<void>(runtime->platforms());
    static_cast<void>(runtime->default_device());
    EXPECT_EQ(loads, 1);
}

TEST(Small_Runtime, TakesDeviceImagesWithoutLoadingABackend)
{
    int loads = 0;
    const auto runtime = runtime_with("", loads);
    constexpr std::byte K_SOMEWHERE{};
    runtime->kernels().remove(&K_SOMEWHERE);
    EXPECT_EQ(&runtime->kernels(), &runtime->kernels());
    EXPECT_EQ(loads, 0);
}

TEST(Small_Runtime, ListsDevicesAndPlatformsInTheOrderOfTheBackends)
{
    int loads = 0;
    const auto runtime = runtime_with("", loads);
    EXPECT_EQ(device_names(*runtime), (Names{"first", "second", "third", "cpu"}));
    EXPECT_EQ(platform_names(*runtime), (Names{"desktop", "server", "machine"}));
}

TEST(Small_Runtime, TellsEachDeviceItsPlaceAndItsPlatform)
{
    int loads = 0;
    const auto runtime = runtime_with("", loads);
    const RuntimeDevice& cpu = *runtime->devices()[3];
    EXPECT_EQ(cpu.position(), 3U);
    EXPECT_EQ(cpu.platform(), 2U);
    EXPECT_EQ(cpu.kind(), DeviceKind::Cpu);
    EXPECT_EQ(cpu.backend().name(), "host");
}

TEST(Small_Runtime, NumbersTheDevicesOfABackendAcrossItsPlatforms)
{
    int loads = 0;
    const auto runtime = runtime_with("cuda:2", loads);
    EXPECT_EQ(device_names(*runtime), Names{"third"});
}

TEST(Small_Runtime, LeavesOutAPlatformWhoseDevicesTheFilterHides)
{
    int loads = 0;
    const auto runtime = runtime_with("cuda:1,host", loads);
    EXPECT_EQ(platform_names(*runtime), (Names{"desktop", "machine"}));
    EXPECT_EQ(runtime->devices()[1]->platform(), 1U);
}

TEST(Small_Runtime, AsksNoBackendTheFilterHides)
{
    int loads = 0;
    int searches = 0;
    auto source = std::make_unique<FakeSource>(loads);
    source->add(std::make_unique<FakeBackend>("hip", &searches));
    source->add(std::make_unique<FakeBackend>("cuda", &searches));
    SushiSYCL::Runtime::Runtime runtime(std::move(source), "cuda");
    const SushiLog::LogCapture capture;
    EXPECT_TRUE(runtime.devices().empty());
    EXPECT_EQ(searches, 1);
}

TEST(Small_Runtime, GivesTheFirstGpuAsTheDefaultDevice)
{
    int loads = 0;
    const auto runtime = runtime_with("host,cuda:1", loads);
    const auto device = runtime->default_device();
    ASSERT_TRUE(device);
    EXPECT_EQ(ask(device.value()->device(), SushiSYCL::Runtime::K_DEVICE_NAME).value(), "second");
}

TEST(Small_Runtime, HasNoDefaultDeviceWhenTheFilterHidesEveryDevice)
{
    const SushiLog::LogCapture capture;
    int loads = 0;
    const auto runtime = runtime_with("hip", loads);
    EXPECT_EQ(runtime->default_device().status(), Status::NoDevice);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_Runtime, LeavesOutADeviceThatDoesNotSayWhatItIs)
{
    const SushiLog::LogCapture capture;
    int loads = 0;
    auto backend = std::make_unique<FakeBackend>("odd");
    backend->add_platform("machine",
                          {SushiSYCL::Runtime::DeviceFacts(), facts_of(DeviceKind::Cpu, "cpu")});
    auto source = std::make_unique<FakeSource>(loads);
    source->add(std::move(backend));
    SushiSYCL::Runtime::Runtime runtime(std::move(source), "");
    EXPECT_EQ(device_names(runtime), Names{"cpu"});
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Medium_Runtime, LoadsItsBackendsOnceForSeveralThreads)
{
    int loads = 0;
    const auto runtime = runtime_with("", loads);
    std::atomic<std::size_t> seen{0};
    {
        std::vector<std::jthread> threads;
        for (int thread = 0; thread < 8; ++thread)
        {
            threads.emplace_back(
                [&]
                {
                    seen += runtime->devices().size();
                });
        }
    }
    EXPECT_EQ(loads, 1);
    EXPECT_EQ(seen, 8U * 4U);
}
