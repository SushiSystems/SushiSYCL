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
    class Medium_KernelBundle : public ::testing::Test
    {
        protected:
            sycl::device host_{sycl::cpu_selector_v};
            sycl::context owner_{host_};
            sycl::kernel_id id_ = sycl::get_kernel_id<TypedKernel>();
            sycl::kernel_bundle<sycl::bundle_state::executable> bundle_ =
                sycl::get_kernel_bundle<sycl::bundle_state::executable>(owner_, {host_}, {id_});
    };
} // namespace

TEST_F(Medium_KernelBundle, SY_IN_MODE(TellsWhatItWasMadeOf))
{
    EXPECT_FALSE(bundle_.empty());
    EXPECT_EQ(bundle_.get_context(), owner_);
    EXPECT_EQ(bundle_.get_backend(), host_.get_backend());
    EXPECT_EQ(bundle_.get_devices(), std::vector<sycl::device>{host_});
    EXPECT_EQ(bundle_.get_kernel_ids(), std::vector<sycl::kernel_id>{id_});
}

TEST_F(Medium_KernelBundle, SY_IN_MODE(HasTheKernelsItWasAskedForAlone))
{
    EXPECT_TRUE(bundle_.has_kernel(id_));
    EXPECT_TRUE(bundle_.has_kernel(id_, host_));
    EXPECT_TRUE(bundle_.has_kernel<TypedKernel>(host_));
    EXPECT_FALSE(bundle_.has_kernel<GivenName>());
    EXPECT_EQ(bundle_.get_kernel<TypedKernel>(), bundle_.get_kernel(id_));
    try
    {
        static_cast<void>(bundle_.get_kernel<GivenName>());
        FAIL() << "the bundle gave a kernel it does not have";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}

TEST_F(Medium_KernelBundle, SY_IN_MODE(IsEqualToItsCopiesAlone))
{
    const auto copy = bundle_;
    EXPECT_EQ(copy, bundle_);
    EXPECT_EQ(std::hash<decltype(bundle_)>()(copy), std::hash<decltype(bundle_)>()(bundle_));
    EXPECT_NE(sycl::get_kernel_bundle<sycl::bundle_state::executable>(owner_, {host_}, {id_}),
              bundle_);
}
