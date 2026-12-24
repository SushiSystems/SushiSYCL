/**************************************************************************/
/* test_usable_spirv.cpp                                                  */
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
 * @file test_usable_spirv.cpp
 * @brief Tests which code of an image an Intel GPU is given.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/usable_spirv.hpp>

#include <gtest/gtest.h>

#include <span>
#include <string_view>

using SushiSYCL::DeviceImage::Image;
using SushiSYCL::LevelZeroBackend::usable_spirv;

TEST(Small_UsableSpirv, FindsTheModuleOfSpir64Alone)
{
    constexpr std::string_view K_CODE = "SPIR-V";
    constexpr std::string_view K_OTHER = "cubin";
    const Image image{
        false,
        {{"nvidia_gpu_sm_86",
          {"kernel"},
          {{{'C', 'U', 'B', 'N'}, std::as_bytes(std::span(K_OTHER))}}},
         {"spir64", {"kernel"}, {{{'S', 'P', 'R', 'V'}, std::as_bytes(std::span(K_CODE))}}}}};
    const auto codes = usable_spirv(image);
    ASSERT_EQ(codes.size(), 1U);
    EXPECT_EQ(codes[0].size(), K_CODE.size());
}
