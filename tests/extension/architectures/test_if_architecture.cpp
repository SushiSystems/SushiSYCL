/**************************************************************************/
/* test_if_architecture.cpp                                               */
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
 * @file test_if_architecture.cpp
 * @brief Tests which function of a chain runs in a pass for the host.
 * @author Mustafa Garip
 * @see tests/extension/architectures/README.md
 */

#include <SushiSYCL/architectures/if_architecture.hpp>

#include <gtest/gtest.h>

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::arch_category;
using experimental::architecture;

/// @brief Is the architecture of this pass, which no GPU has.
constexpr architecture K_OWN = SushiSYCL::Extension::K_PASS_ARCHITECTURE;

TEST(Small_IfArchitecture, RunsTheFunctionOfItsOwnArchitecture)
{
    int number = 0;
    experimental::if_architecture_is<architecture::nvidia_gpu_sm_86, K_OWN>(
        [&number]
        {
            number = 1;
        })
        .otherwise(
            [&number]
            {
                number = 2;
            });
    EXPECT_EQ(number, 1);
}

TEST(Small_IfArchitecture, RunsTheFirstFunctionWhoseConditionHolds)
{
    int number = 0;
    experimental::if_architecture_is<arch_category::nvidia_gpu>(
        [&number]
        {
            number = 1;
        })
        .else_if_architecture_is_ge<K_OWN>(
            [&number]
            {
                number = 2;
            })
        .else_if_architecture_is<K_OWN>(
            [&number]
            {
                number = 3;
            })
        .otherwise(
            [&number]
            {
                number = 4;
            });
    EXPECT_EQ(number, 2);
}

TEST(Small_IfArchitecture, RunsTheLastFunctionWhenNoConditionHolds)
{
    int number = 0;
    const auto add_ten = [&number]
    {
        number += 10;
    };
    experimental::if_architecture_is_lt<architecture::amd_gpu_gfx1036>(add_ten)
        .else_if_architecture_is_le<architecture::nvidia_gpu_sm_90>(add_ten)
        .else_if_architecture_is_between<architecture::intel_gpu_bdw, architecture::intel_gpu_pvc>(
            add_ten)
        .otherwise(
            [&number]
            {
                ++number;
            });
    EXPECT_EQ(number, 1);
}
