/**************************************************************************/
/* test_kernels.cpp                                                       */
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
 * @file test_kernels.cpp
 * @brief Tests that kernels compiled through `sushisycl++` for `host` run in the program.
 * @author Mustafa Garip
 * @see tests/compiler/host_target/README.md
 */

#include <SushiSYCL/host_target/host_target.hpp>

#include <gtest/gtest.h>

#include "host_kernel.hpp"

TEST(Small_HostTargetKernel, RunsWithItsCapturesInCxx17)
{
    const HostKernelResult result = launch_host_kernel_cxx17(41);

    EXPECT_EQ(result.value, 42);
    EXPECT_EQ(result.symbol, "_ZTS10HostKernel");
}

TEST(Small_HostTargetKernel, RunsWithItsCapturesInCxx26)
{
    const HostKernelResult result = launch_host_kernel_cxx26(41);

    EXPECT_EQ(result.value, 42);
    EXPECT_EQ(result.symbol, "_ZTS10HostKernel");
}
