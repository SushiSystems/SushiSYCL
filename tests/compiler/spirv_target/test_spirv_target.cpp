/**************************************************************************/
/* test_spirv_target.cpp                                                  */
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
 * @file test_spirv_target.cpp
 * @brief Tests which name the SPIR-V target answers to.
 * @author Mustafa Garip
 * @see tests/compiler/spirv_target/README.md
 */

#include <SushiSYCL/spirv_target/spirv_target.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/driver/machine_devices.hpp>

using SushiSYCL::Compiler::SpirvTarget;

using Names = std::vector<std::string>;

TEST(Small_SpirvTarget, ClaimsItsOwnSpellingAndNoOtherName)
{
    const SpirvTarget target;

    EXPECT_TRUE(target.claims("spir64"));
    EXPECT_FALSE(target.claims("spir64_gen"));
    EXPECT_FALSE(target.claims(""));
}

TEST(Small_SpirvTarget, ServesTheDevicesOfLevelZeroWhateverTheirArchitecture)
{
    EXPECT_EQ(SpirvTarget().names_on({{"cuda", 1}, {"level_zero", 0}, {"level_zero", 5}}),
              Names{"spir64"});
    EXPECT_EQ(SpirvTarget().names_on({{"cuda", 1}}), Names{});
    EXPECT_EQ(SpirvTarget().portable_names(), Names{"spir64"});
}

TEST(Small_SpirvTarget, HasAPassOfItsOwn)
{
    EXPECT_NE(SpirvTarget().device_compiler(), nullptr);
}
