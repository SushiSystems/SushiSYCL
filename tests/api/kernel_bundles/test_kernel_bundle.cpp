/**************************************************************************/
/* test_kernel_bundle.cpp                                                 */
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
 * @file test_kernel_bundle.cpp
 * @brief Checks what a bundle says about its kernels.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel_bundle.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <vector>

#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/kernel_bundles/find_kernel_bundle.hpp>

#include "language_mode.hpp"
#include "listed_kernels.hpp"

using namespace SushiSYCL::KernelBundlesTests;

namespace
{
    /// @brief Holds a bundle of one kernel for the host device.
    struct HostBundle
    {
            sycl::device host{sycl::cpu_selector_v};
            sycl::context owner{host};
            sycl::kernel_id id = sycl::get_kernel_id<TypedKernel>();
            sycl::kernel_bundle<sycl::bundle_state::executable> bundle =
                sycl::get_kernel_bundle<sycl::bundle_state::executable>(owner, {host}, {id});
    };
} // namespace

TEST(Medium_KernelBundle, SY_IN_MODE(TellsWhatItWasMadeOf))
{
    const HostBundle made;
    EXPECT_FALSE(made.bundle.empty());
    EXPECT_EQ(made.bundle.get_context(), made.owner);
    EXPECT_EQ(made.bundle.get_backend(), made.host.get_backend());
    EXPECT_EQ(made.bundle.get_devices(), std::vector<sycl::device>{made.host});
    EXPECT_EQ(made.bundle.get_kernel_ids(), std::vector<sycl::kernel_id>{made.id});
}

TEST(Medium_KernelBundle, SY_IN_MODE(HasTheKernelsItWasAskedForAlone))
{
    const HostBundle made;
    EXPECT_TRUE(made.bundle.has_kernel(made.id));
    EXPECT_TRUE(made.bundle.has_kernel(made.id, made.host));
    EXPECT_TRUE(made.bundle.has_kernel<TypedKernel>(made.host));
    EXPECT_FALSE(made.bundle.has_kernel<GivenName>());
    EXPECT_EQ(made.bundle.get_kernel<TypedKernel>(), made.bundle.get_kernel(made.id));
    try
    {
        static_cast<void>(made.bundle.get_kernel<GivenName>());
        FAIL() << "the bundle gave a kernel it does not have";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}

TEST(Medium_KernelBundle, SY_IN_MODE(IsEqualToItsCopiesAlone))
{
    const HostBundle made;
    const auto copy = made.bundle;
    EXPECT_EQ(copy, made.bundle);
    const std::hash<sycl::kernel_bundle<sycl::bundle_state::executable>> hash;
    EXPECT_EQ(hash(copy), hash(made.bundle));
    EXPECT_NE(HostBundle().bundle, made.bundle);
}
