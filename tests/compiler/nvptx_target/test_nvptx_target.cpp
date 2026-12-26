/**************************************************************************/
/* test_nvptx_target.cpp                                                  */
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
 * @file test_nvptx_target.cpp
 * @brief Tests which names the NVIDIA target answers to.
 * @author Mustafa Garip
 * @see tests/compiler/nvptx_target/README.md
 */

#include <SushiSYCL/nvptx_target/nvptx_target.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/driver/machine_devices.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

using SushiSYCL::architecture_number;
using SushiSYCL::ArchitectureFamily;
using SushiSYCL::Compiler::NvptxTarget;

using Names = std::vector<std::string>;

TEST(Small_NvptxTarget, ClaimsTheArchitecturesItCanCompileFor)
{
    const NvptxTarget target("tools");

    EXPECT_TRUE(target.claims("nvidia_gpu_sm_86"));
    EXPECT_TRUE(target.claims("nvidia_gpu_sm_120"));
    EXPECT_FALSE(target.claims("nvidia_gpu_sm_60"));
    EXPECT_FALSE(target.claims("nvidia_gpu_sm_"));
    EXPECT_FALSE(target.claims("host"));
}

TEST(Small_NvptxTarget, ClaimsAnArchitectureTheDriverFinishes)
{
    const NvptxTarget target("tools");

    EXPECT_TRUE(target.claims("nvidia_gpu_sm_75-generic"));
    EXPECT_FALSE(target.claims("nvidia_gpu_sm_60-generic"));
    EXPECT_FALSE(target.claims("nvidia_gpu_sm_75-genericx"));
}

TEST(Small_NvptxTarget, ReachesEveryGpuFromTuringOnWithOnePortableName)
{
    const Names names = NvptxTarget("tools").portable_names();

    EXPECT_EQ(names, Names{"nvidia_gpu_sm_75-generic"});
    EXPECT_TRUE(NvptxTarget("tools").claims(names[0]));
}

/// @brief Holds a GPU and the name that compiles for it.
struct GpuName
{
        std::string_view label;     /**< Names the row in the test's name. */
        ArchitectureFamily family;  /**< Is the maker of the GPU. */
        std::uint64_t major;        /**< Is the major number of its architecture. */
        std::uint64_t minor;        /**< Is the minor one. */
        std::vector<std::string> names; /**< Is the answer. */
};

/// @brief Asks for the name of one GPU per row.
class Small_NvptxTargetName : public testing::TestWithParam<GpuName>
{
};

TEST_P(Small_NvptxTargetName, IsTheNewestWhoseCodeTheGpuRuns)
{
    const GpuName& row = GetParam();

    EXPECT_EQ(NvptxTarget("tools").names_on(
                  {{"cuda", architecture_number(row.family, row.major, row.minor)}}),
              row.names);
}

INSTANTIATE_TEST_SUITE_P(
    Small_Gpus, Small_NvptxTargetName,
    testing::Values(
        GpuName{"Known", ArchitectureFamily::Nvidia, 8, 6, {"nvidia_gpu_sm_86"}},
        GpuName{"LaterMinorVersion", ArchitectureFamily::Nvidia, 12, 1, {"nvidia_gpu_sm_120"}},
        GpuName{"LaterGeneration",
                ArchitectureFamily::Nvidia,
                13,
                0,
                {"nvidia_gpu_sm_120-generic"}},
        GpuName{"OlderThanAll", ArchitectureFamily::Nvidia, 6, 1, {}},
        GpuName{"OtherVendor", ArchitectureFamily::Amd, 10, 3, {}}),
    [](const testing::TestParamInfo<GpuName>& row)
    {
        return std::string(row.param.label);
    });

TEST(Small_NvptxTarget, HasAPassOfItsOwn)
{
    EXPECT_NE(NvptxTarget("tools").device_compiler(), nullptr);
}
