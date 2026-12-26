/**************************************************************************/
/* test_amdgcn_target.cpp                                                 */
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
 * @file test_amdgcn_target.cpp
 * @brief Tests which names the AMD target answers to.
 * @author Mustafa Garip
 * @see tests/compiler/amdgcn_target/README.md
 */

#include <SushiSYCL/amdgcn_target/amdgcn_target.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/driver/machine_devices.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

using SushiSYCL::architecture_number;
using SushiSYCL::ArchitectureFamily;
using SushiSYCL::Compiler::AmdgcnTarget;

using Names = std::vector<std::string>;

TEST(Small_AmdgcnTarget, ClaimsTheArchitecturesWithWavesOf32)
{
    const AmdgcnTarget target("tools");

    EXPECT_TRUE(target.claims("amd_gpu_gfx1036"));
    EXPECT_TRUE(target.claims("amd_gpu_gfx1201"));
    EXPECT_FALSE(target.claims("amd_gpu_gfx906"));
    EXPECT_FALSE(target.claims("amd_gpu_gfx90a"));
    EXPECT_FALSE(target.claims("amd_gpu_gfx10364"));
    EXPECT_FALSE(target.claims("gfx1036"));
}

TEST(Small_AmdgcnTarget, ClaimsTheGenericArchitecturesWithWavesOf32)
{
    const AmdgcnTarget target("tools");

    EXPECT_TRUE(target.claims("amd_gpu_gfx10-1-generic"));
    EXPECT_TRUE(target.claims("amd_gpu_gfx10-3-generic"));
    EXPECT_TRUE(target.claims("amd_gpu_gfx11-generic"));
    EXPECT_TRUE(target.claims("amd_gpu_gfx12-generic"));
    EXPECT_FALSE(target.claims("amd_gpu_gfx9-generic"));
    EXPECT_FALSE(target.claims("amd_gpu_gfx10_3_generic"));
}

TEST(Small_AmdgcnTarget, NamesTheArchitectureOfEachGpuWithWavesOf32)
{
    const Names names = AmdgcnTarget("tools").names_on(
        {{"hip", architecture_number(ArchitectureFamily::Amd, 10, 3, 6)},
         {"hip", architecture_number(ArchitectureFamily::Amd, 9, 0, 10)},
         {"cuda", architecture_number(ArchitectureFamily::Nvidia, 12, 0)},
         {"hip", architecture_number(ArchitectureFamily::Amd, 12, 0, 1)},
         {"hip", 0}});

    EXPECT_EQ(names, (Names{"amd_gpu_gfx1036", "amd_gpu_gfx1201"}));
}

TEST(Small_AmdgcnTarget, CoversEveryFamilyOnceInAPortableProgram)
{
    const AmdgcnTarget target("tools");

    EXPECT_EQ(target.portable_names(),
              (Names{"amd_gpu_gfx10-1-generic", "amd_gpu_gfx10-3-generic", "amd_gpu_gfx11-generic",
                     "amd_gpu_gfx12-generic"}));
}

TEST(Small_AmdgcnTarget, HasAPassOfItsOwn)
{
    EXPECT_NE(AmdgcnTarget("tools").device_compiler(), nullptr);
}
