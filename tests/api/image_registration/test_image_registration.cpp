/**************************************************************************/
/* test_image_registration.cpp                                            */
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
 * @file test_image_registration.cpp
 * @brief Tests that the runtime of the process knows an image exactly as long as its registration.
 * @author Mustafa Garip
 * @see tests/api/image_registration/README.md
 */

#include <SushiSYCL/image_registration/image_registration.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/device_image/image_writer.hpp>
#include <SushiSYCL/kernel_registry/kernel_registry.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>
#include <SushiSYCL/status/status.hpp>

using SushiSYCL::ImageRegistration;
using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::RecordingContext;

namespace
{
    /// @brief Names a source by its address.
    constexpr char K_SOURCE = 0;

    /// @brief Returns the bytes of an image with the kernel `fill`.
    std::vector<std::byte> image_with_fill()
    {
        static constexpr std::byte K_CODE[1] = {};
        return SushiSYCL::DeviceImage::write_image(
                   {false, {{"some_target", {"fill"}, {{{'C', 'O', 'D', 'E'}, K_CODE}}}}})
            .bytes;
    }

    /// @brief Looks the kernel `fill` of the source up in the runtime of the process.
    Status find_fill()
    {
        RecordingContext context;
        SushiSYCL::Runtime::KernelSlot slot{"fill", &K_SOURCE, nullptr, {}};
        return SushiSYCL::Runtime::process_runtime().kernels().find(slot, 0, context).status();
    }
} // namespace

TEST(Small_ImageRegistration, GivesTheRuntimeTheImageUntilItEnds)
{
    const SushiLog::LogCapture capture;
    const std::vector<std::byte> image = image_with_fill();
    {
        const ImageRegistration registration(
            &K_SOURCE, reinterpret_cast<const unsigned char*>(image.data()), image.size());
        EXPECT_EQ(find_fill(), Status::Ok);
    }
    EXPECT_EQ(find_fill(), Status::Unsupported);
}

TEST(Small_ImageRegistration, LogsAnImageTheRuntimeCannotRead)
{
    const SushiLog::LogCapture capture;
    alignas(16) constexpr unsigned char K_NO_IMAGE[16] = {'t', 'e', 'x', 't'};
    const ImageRegistration registration(&K_SOURCE, K_NO_IMAGE, sizeof(K_NO_IMAGE));
    EXPECT_EQ(capture.records().size(), 1U);
}
