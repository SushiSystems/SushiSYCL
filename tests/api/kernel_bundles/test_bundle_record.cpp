/**************************************************************************/
/* test_bundle_record.cpp                                                 */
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
 * @file test_bundle_record.cpp
 * @brief Checks what a bundle asks of its devices and kernels.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/bundle_record.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/devices/device_selector.hpp>

#include "host_only_kernel.hpp"

using SushiSYCL::KernelBundlesTests::ListedKernels;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns the name of the kernel @p type_name of @p kernels.
    sycl::kernel_id id_of(const char* type_name, const ListedKernels& kernels)
    {
        KernelReference kernel = nullptr;
        require(find_kernel(type_name, &kernels, kernel), "the search for a kernel");
        return KernelIdAccess::make(kernel);
    }
} // namespace

TEST(Small_BundleRecord, KeepsTheFirstOfEqualValues)
{
    EXPECT_EQ(without_repeats(std::vector<int>{3, 1, 3, 2, 1}), (std::vector<int>{3, 1, 2}));
    EXPECT_TRUE(holds(std::vector<int>{3, 1}, 1));
    EXPECT_FALSE(holds(std::vector<int>{3, 1}, 2));
}

TEST(Medium_BundleRecord, AsksEachDeviceForItsCode)
{
    const ListedKernels kernels;
    const sycl::device host{sycl::cpu_selector_v};
    EXPECT_TRUE(runs_on(id_of("HostOnly", kernels), host));
    EXPECT_FALSE(runs_on(id_of("NoCode", kernels), host));
    EXPECT_TRUE(runs_on_any(id_of("HostOnly", kernels), {host, host}));
    EXPECT_FALSE(runs_on_any(id_of("HostOnly", kernels), {}));
}

TEST(Medium_BundleRecord, RefusesAListWithoutADevice)
{
    const sycl::device host{sycl::cpu_selector_v};
    const sycl::context owner(host);
    EXPECT_NO_THROW(require_members(owner, {host}));
    try
    {
        require_members(owner, {});
        FAIL() << "an empty list was taken";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}
