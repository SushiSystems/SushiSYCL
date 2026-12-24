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

#include <span>
#include <string_view>

using SushiSYCL::DeviceImage::Image;
using SushiSYCL::HipBackend::usable_hip_code;

namespace
{
    constexpr std::string_view K_CODE = "code object";

    /// @brief Returns an image for `gfx1036` alone.
    Image image_for_gfx1036()
    {
        return {false,
                {{"amd_gpu_gfx1036",
                  {"kernel"},
                  {{{'H', 'S', 'A', 'C'}, std::as_bytes(std::span(K_CODE))}}}}};
    }
} // namespace

TEST(Small_UsableHipCode, GivesTheArchitectureItsCodeObject)
{
    const Image image = image_for_gfx1036();
    const auto codes = usable_hip_code(image, "gfx1036");
    ASSERT_EQ(codes.size(), 1U);
    EXPECT_EQ(codes[0].size(), K_CODE.size());
}

TEST(Small_UsableHipCode, GivesAnotherArchitectureNothing)
{
    const Image image = image_for_gfx1036();
    EXPECT_TRUE(usable_hip_code(image, "gfx1030").empty());
    EXPECT_TRUE(usable_hip_code(image, "gfx103").empty());
    EXPECT_TRUE(usable_hip_code(image, "").empty());
}
