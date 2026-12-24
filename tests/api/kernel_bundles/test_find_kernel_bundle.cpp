/**************************************************************************/
/* test_find_kernel_bundle.cpp                                            */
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
 * @file test_find_kernel_bundle.cpp
 * @brief Checks how a program gets the bundle of its kernels.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/find_kernel_bundle.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/devices/device_selector.hpp>

#include "language_mode.hpp"
#include "listed_kernels.hpp"

using namespace SushiSYCL::KernelBundlesTests;
using sycl::bundle_state;

namespace
{
    /// @brief Holds the host device and a context of it.
    struct HostContext
    {
            sycl::device host{sycl::cpu_selector_v};
            sycl::context owner{host};
    };
} // namespace

TEST(Medium_FindKernelBundle, SY_IN_MODE(TakesEveryKernelOfTheProgramWithoutAList))
{
    const HostContext on;
    const auto bundle = sycl::get_kernel_bundle<bundle_state::executable>(on.owner);
    EXPECT_TRUE(bundle.has_kernel<TypedKernel>());
    EXPECT_TRUE(bundle.has_kernel<GivenName>());
    EXPECT_TRUE(sycl::has_kernel_bundle<bundle_state::executable>(on.owner));
}

TEST(Medium_FindKernelBundle, SY_IN_MODE(TakesEachDeviceAndKernelOnce))
{
    const HostContext on;
    const sycl::kernel_id id = sycl::get_kernel_id<GivenName>();
    const auto bundle =
        sycl::get_kernel_bundle<bundle_state::executable>(on.owner, {on.host, on.host}, {id, id});
    EXPECT_EQ(bundle.get_devices().size(), 1U);
    EXPECT_EQ(bundle.get_kernel_ids().size(), 1U);
}

TEST(Medium_FindKernelBundle, SY_IN_MODE(SaysWhereAKernelRuns))
{
    const HostContext on;
    EXPECT_TRUE(sycl::is_compatible<TypedKernel>(on.host));
    EXPECT_TRUE(sycl::is_compatible({sycl::get_kernel_id<GivenName>()}, on.host));
    EXPECT_TRUE((sycl::has_kernel_bundle<TypedKernel, bundle_state::executable>(on.owner)));
    EXPECT_FALSE((sycl::has_kernel_bundle<TypedKernel, bundle_state::input>(on.owner)));
}

TEST(Medium_FindKernelBundle, SY_IN_MODE(RefusesAnEmptyListOfDevices))
{
    const HostContext on;
    try
    {
        static_cast<void>(
            sycl::get_kernel_bundle<bundle_state::executable>(on.owner,
                                                              std::vector<sycl::device>{}));
        FAIL() << "a bundle was made for no device";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}
