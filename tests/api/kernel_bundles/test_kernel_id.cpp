/**************************************************************************/
/* test_kernel_id.cpp                                                     */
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
 * @file test_kernel_id.cpp
 * @brief Checks the names of kernels.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel_id.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <type_traits>
#include <vector>

#include <SushiSYCL/exceptions/exception.hpp>

#include "language_mode.hpp"
#include "listed_kernels.hpp"

using namespace SushiSYCL::KernelBundlesTests;

static_assert(!std::is_default_constructible_v<sycl::kernel_id>);

TEST(Small_KernelId, SY_IN_MODE(IsTheSameForTheSameKernel))
{
    const sycl::kernel_id typed = sycl::get_kernel_id<TypedKernel>();
    const sycl::kernel_id named = sycl::get_kernel_id<GivenName>();
    EXPECT_EQ(typed, sycl::get_kernel_id<TypedKernel>());
    EXPECT_NE(typed, named);
    EXPECT_EQ(std::hash<sycl::kernel_id>()(typed),
              std::hash<sycl::kernel_id>()(sycl::get_kernel_id<TypedKernel>()));
    EXPECT_STREQ(named.get_name(), __builtin_sycl_unique_stable_name(GivenName));
}

TEST(Small_KernelId, SY_IN_MODE(IsRefusedForATypeNobodyLaunches))
{
    try
    {
        static_cast<void>(sycl::get_kernel_id<UnlaunchedKernel>());
        FAIL() << "a kernel was found";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}

TEST(Small_KernelId, SY_IN_MODE(IsInTheListOfAllKernels))
{
    const std::vector<sycl::kernel_id> ids = sycl::get_kernel_ids();
    EXPECT_EQ(std::count(ids.begin(), ids.end(), sycl::get_kernel_id<TypedKernel>()), 1);
    EXPECT_EQ(std::count(ids.begin(), ids.end(), sycl::get_kernel_id<GivenName>()), 1);
}
