/**************************************************************************/
/* test_usable_hip_code.cpp                                               */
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
 * @file test_usable_hip_code.cpp
 * @brief Tests which code of an image an AMD GPU is given.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/usable_hip_code.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <span>
#include <string_view>

using SushiSYCL::DeviceImage::Image;
using SushiSYCL::DeviceImage::ImageTarget;
using SushiSYCL::HipBackend::usable_hip_code;

namespace
{
    constexpr std::string_view K_NATIVE = "code for one GPU";
    constexpr std::string_view K_GENERIC = "code for a family of GPUs";

    /// @brief Returns the entry of @p code compiled for @p target.
    ImageTarget compiled_for(std::string_view target, std::string_view code)
    {
        return {target, {"kernel"}, {{{'H', 'S', 'A', 'C'}, std::as_bytes(std::span(code))}}};
    }

    /// @brief Returns the text the bytes @p code hold.
    std::string_view text_of(std::span<const std::byte> code)
    {
        return {reinterpret_cast<const char*>(code.data()), code.size()};
    }
} // namespace

TEST(Small_UsableHipCode, GivesTheArchitectureItsCodeObject)
{
    const Image image{false, {compiled_for("amd_gpu_gfx1036", K_NATIVE)}};
    const auto codes = usable_hip_code(image, "gfx1036");
    ASSERT_EQ(codes.size(), 1U);
    EXPECT_EQ(text_of(codes[0]), K_NATIVE);
}

TEST(Small_UsableHipCode, GivesAnotherArchitectureNothing)
{
    const Image image{false, {compiled_for("amd_gpu_gfx1036", K_NATIVE)}};
    EXPECT_TRUE(usable_hip_code(image, "gfx1030").empty());
    EXPECT_TRUE(usable_hip_code(image, "gfx103").empty());
    EXPECT_TRUE(usable_hip_code(image, "").empty());
}

TEST(Small_UsableHipCode, GivesEveryGpuOfAFamilyItsGenericCode)
{
    const Image image{false, {compiled_for("amd_gpu_gfx10-3-generic", K_GENERIC)}};
    ASSERT_EQ(usable_hip_code(image, "gfx1030").size(), 1U);
    ASSERT_EQ(usable_hip_code(image, "gfx1036").size(), 1U);
    EXPECT_TRUE(usable_hip_code(image, "gfx1013").empty());
    EXPECT_TRUE(usable_hip_code(image, "gfx1100").empty());
}

TEST(Small_UsableHipCode, PutsTheCodeOfTheGpuItselfBeforeTheGenericCode)
{
    const Image image{false,
                      {compiled_for("amd_gpu_gfx10-3-generic", K_GENERIC),
                       compiled_for("amd_gpu_gfx1036", K_NATIVE)}};
    const auto codes = usable_hip_code(image, "gfx1036");
    ASSERT_EQ(codes.size(), 2U);
    EXPECT_EQ(text_of(codes[0]), K_NATIVE);
    EXPECT_EQ(text_of(codes[1]), K_GENERIC);
}
