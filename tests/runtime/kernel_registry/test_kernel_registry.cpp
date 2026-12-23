/**************************************************************************/
/* test_kernel_registry.cpp                                               */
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
 * @file test_kernel_registry.cpp
 * @brief Tests how the registry finds the code of a kernel and when it unloads it.
 * @author Mustafa Garip
 * @see tests/runtime/kernel_registry/README.md
 */

#include <SushiSYCL/kernel_registry/kernel_registry.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/device_image/image_writer.hpp>
#include <SushiSYCL/kernel_registry/host_kernels.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>

using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::RecordingContext;
using namespace SushiSYCL::Runtime;

using Calls = std::vector<std::string>;

namespace
{
    /// @brief Names two binaries by their addresses.
    constexpr char K_BINARIES[2] = {};

    /// @brief Returns the bytes of an image that holds the kernel @p name for one target.
    std::vector<std::byte> image_with(std::string_view name)
    {
        static constexpr std::byte K_CODE[1] = {};
        return SushiSYCL::DeviceImage::write_image(
                   {false, {{"some_target", {name}, {{{'C', 'O', 'D', 'E'}, K_CODE}}}}})
            .bytes;
    }

    /// @brief Hands out the address of a kernel's table, as the host backend does.
    class AddressesOfHostKernels final : public HostKernelCapability
    {
        public:
            KernelHandle
            handle_of(const SushiSYCL::TargetHost::HostKernel& kernel) const noexcept override
            {
                return &kernel;
            }
    };
} // namespace

TEST(Small_KernelRegistry, FindsAKernelInTheImageOfItsBinary)
{
    RecordingContext context;
    KernelRegistry registry;
    const std::vector<std::byte> image = image_with("fill");
    ASSERT_EQ(registry.add(&K_BINARIES[0], image), Status::Ok);
    KernelSlot slot{"fill", &K_BINARIES[0], nullptr, {}};
    EXPECT_TRUE(registry.find(slot, 0, context));
    EXPECT_EQ(context.recording().calls, Calls{"find fill"});
}

TEST(Small_KernelRegistry, AsksTheBackendOncePerDevice)
{
    RecordingContext first;
    RecordingContext second;
    KernelRegistry registry;
    const std::vector<std::byte> image = image_with("fill");
    ASSERT_EQ(registry.add(&K_BINARIES[0], image), Status::Ok);
    KernelSlot slot{"fill", &K_BINARIES[0], nullptr, {}};
    const KernelHandle handle = registry.find(slot, 0, first).value();
    EXPECT_EQ(registry.find(slot, 0, first).value(), handle);
    EXPECT_EQ(first.recording().calls.size(), 1U);
    EXPECT_TRUE(registry.find(slot, 1, second));
    EXPECT_EQ(second.recording().calls.size(), 1U);
}

TEST(Small_KernelRegistry, LooksADeviceBeyondTheSlotUpAtEachLaunch)
{
    RecordingContext context;
    KernelRegistry registry;
    const std::vector<std::byte> image = image_with("fill");
    ASSERT_EQ(registry.add(&K_BINARIES[0], image), Status::Ok);
    KernelSlot slot{"fill", &K_BINARIES[0], nullptr, {}};
    const KernelHandle handle = registry.find(slot, KernelSlot::K_DEVICES, context).value();
    EXPECT_EQ(registry.find(slot, KernelSlot::K_DEVICES, context).value(), handle);
    EXPECT_EQ(context.recording().calls.size(), 2U);
}

TEST(Small_KernelRegistry, UsesTheHostsCodeWhereTheDeviceRunsIt)
{
    RecordingContext context;
    AddressesOfHostKernels host_kernels;
    context.offer<HostKernelCapability>(host_kernels);
    KernelRegistry registry;
    constexpr SushiSYCL::TargetHost::HostKernel K_KERNEL{nullptr, nullptr};
    KernelSlot slot{"fill", &K_BINARIES[0], &K_KERNEL, {}};
    EXPECT_EQ(registry.find(slot, 0, context).value(), &K_KERNEL);
    EXPECT_TRUE(context.recording().calls.empty());
}

TEST(Small_KernelRegistry, RefusesAKernelWithoutCodeForTheDeviceAndSaysSo)
{
    const SushiLog::LogCapture capture;
    RecordingContext context;
    AddressesOfHostKernels host_kernels;
    context.offer<HostKernelCapability>(host_kernels);
    KernelRegistry registry;
    KernelSlot slot{"fill", &K_BINARIES[0], nullptr, {}};
    EXPECT_EQ(registry.find(slot, 0, context).status(), Status::Unsupported);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_KernelRegistry, LeavesTheImagesOfOtherBinariesOut)
{
    const SushiLog::LogCapture capture;
    RecordingContext context;
    KernelRegistry registry;
    const std::vector<std::byte> image = image_with("fill");
    ASSERT_EQ(registry.add(&K_BINARIES[1], image), Status::Ok);
    KernelSlot slot{"fill", &K_BINARIES[0], nullptr, {}};
    EXPECT_EQ(registry.find(slot, 0, context).status(), Status::Unsupported);
    EXPECT_TRUE(context.recording().calls.empty());
}

TEST(Small_KernelRegistry, TriesTheNextImageWhenOneHasNoCodeForTheDevice)
{
    RecordingContext context;
    context.recording().kernels = {Status::Unsupported};
    KernelRegistry registry;
    const std::vector<std::byte> first = image_with("fill");
    const std::vector<std::byte> second = image_with("fill");
    ASSERT_EQ(registry.add(&K_BINARIES[0], first), Status::Ok);
    ASSERT_EQ(registry.add(&K_BINARIES[0], second), Status::Ok);
    KernelSlot slot{"fill", &K_BINARIES[0], nullptr, {}};
    EXPECT_TRUE(registry.find(slot, 0, context));
    EXPECT_EQ(context.recording().calls, (Calls{"find fill", "find fill"}));
}

TEST(Small_KernelRegistry, UnloadsARemovedImageAtTheNextSearch)
{
    RecordingContext context;
    KernelRegistry registry;
    const std::vector<std::byte> first = image_with("fill");
    const std::vector<std::byte> second = image_with("scale");
    ASSERT_EQ(registry.add(&K_BINARIES[0], first), Status::Ok);
    ASSERT_EQ(registry.add(&K_BINARIES[1], second), Status::Ok);
    KernelSlot fill{"fill", &K_BINARIES[0], nullptr, {}};
    KernelSlot scale{"scale", &K_BINARIES[1], nullptr, {}};
    ASSERT_TRUE(registry.find(fill, 0, context));
    registry.remove(first.data());
    EXPECT_EQ(context.recording().calls, Calls{"find fill"});
    ASSERT_TRUE(registry.find(scale, 0, context));
    EXPECT_EQ(context.recording().calls, (Calls{"find fill", "release image", "find scale"}));
}

TEST(Small_KernelRegistry, RefusesBytesThatAreNoImage)
{
    const SushiLog::LogCapture capture;
    KernelRegistry registry;
    const std::vector<std::byte> bytes(64);
    EXPECT_EQ(registry.add(&K_BINARIES[0], bytes), Status::Unsupported);
    EXPECT_EQ(capture.records().size(), 1U);
}
