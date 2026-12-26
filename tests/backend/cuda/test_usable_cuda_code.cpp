/**************************************************************************/
/* test_usable_cuda_code.cpp                                              */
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
 * @file test_usable_cuda_code.cpp
 * @brief Tests which code of an image an NVIDIA GPU is given.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/usable_cuda_code.hpp>

#include <gtest/gtest.h>

#include <span>
#include <string>
#include <string_view>
#include <vector>

using SushiSYCL::CudaBackend::usable_cuda_code;
using SushiSYCL::DeviceImage::Image;
using SushiSYCL::DeviceImage::ImageTarget;

namespace
{
    using Names = std::vector<std::string>;

    /// @brief Returns a target with a cubin and a PTX that hold their own names.
    ImageTarget target_of(std::string_view name, std::string_view cubin, std::string_view ptx)
    {
        return {name,
                {"kernel"},
                {{{'C', 'U', 'B', 'N'}, std::as_bytes(std::span(cubin))},
                 {{'P', 'T', 'X', ' '}, std::as_bytes(std::span(ptx))}}};
    }

    /// @brief Returns the names of the code a GPU of @p capability is given.
    Names names_for(const Image& image, int capability)
    {
        Names names;
        for (const auto& code : usable_cuda_code(image, capability))
        {
            names.emplace_back(reinterpret_cast<const char*>(code.data()), code.size());
        }
        return names;
    }

    /// @brief Returns an image for three NVIDIA GPUs and one of AMD.
    Image image_for_four()
    {
        return {false,
                {target_of("nvidia_gpu_sm_75", "cubin 75", "ptx 75"),
                 target_of("nvidia_gpu_sm_86", "cubin 86", "ptx 86"),
                 target_of("nvidia_gpu_sm_80", "cubin 80", "ptx 80"),
                 target_of("amd_gpu_gfx1036", "other", "other")}};
    }
} // namespace

TEST(Small_UsableCudaCode, PutsTheNewestCubinOfTheMajorVersionFirst)
{
    EXPECT_EQ(names_for(image_for_four(), 86),
              (Names{"cubin 86", "cubin 80", "ptx 86", "ptx 80", "ptx 75"}));
}

TEST(Small_UsableCudaCode, LeavesOutTheCubinOfALaterMinorVersion)
{
    EXPECT_EQ(names_for(image_for_four(), 80), (Names{"cubin 80", "ptx 80", "ptx 75"}));
}

TEST(Small_UsableCudaCode, GivesALaterMajorVersionThePtxAlone)
{
    EXPECT_EQ(names_for(image_for_four(), 120), (Names{"ptx 86", "ptx 80", "ptx 75"}));
}

TEST(Small_UsableCudaCode, PutsThePtxOfAGenericTargetAfterACubin)
{
    const std::string_view text = "ptx 75 generic";
    const Image image{false,
                      {{"nvidia_gpu_sm_75-generic",
                        {"kernel"},
                        {{{'P', 'T', 'X', ' '}, std::as_bytes(std::span(text))}}},
                       target_of("nvidia_gpu_sm_86", "cubin 86", "ptx 86")}};

    EXPECT_EQ(names_for(image, 86), (Names{"cubin 86", "ptx 86", "ptx 75 generic"}));
    EXPECT_EQ(names_for(image, 80), (Names{"ptx 75 generic"}));
    EXPECT_EQ(names_for(image, 70), Names{});
}

TEST(Small_UsableCudaCode, GivesAnOlderGpuNothing)
{
    EXPECT_EQ(names_for(image_for_four(), 61), Names{});
}
