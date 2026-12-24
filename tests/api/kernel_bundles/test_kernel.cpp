/**************************************************************************/
/* test_kernel.cpp                                                        */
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
 * @file test_kernel.cpp
 * @brief Checks what a kernel of a bundle says about itself.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel.hpp>

#include <gtest/gtest.h>

#include <functional>

#include <SushiSYCL/devices/device_queries.hpp>
#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/kernel_bundles/find_kernel_bundle.hpp>
#include <SushiSYCL/kernel_bundles/kernel_bundle.hpp>

#include "language_mode.hpp"
#include "listed_kernels.hpp"

using namespace SushiSYCL::KernelBundlesTests;

namespace
{
    /// @brief Holds a kernel that is ready for the host device.
    struct ReadyKernel
    {
            sycl::device host{sycl::cpu_selector_v};
            sycl::context owner{host};
            sycl::kernel kernel =
                sycl::get_kernel_bundle<TypedKernel, sycl::bundle_state::executable>(owner)
                    .get_kernel<TypedKernel>();
    };
} // namespace

TEST(Medium_Kernel, SY_IN_MODE(TakesTheGroupsOfTheHostDevice))
{
    const ReadyKernel ready;
    namespace questions = sycl::info::kernel_device_specific;
    EXPECT_EQ(ready.kernel.get_info<questions::work_group_size>(ready.host),
              ready.host.get_info<sycl::info::device::max_work_group_size>());
    EXPECT_EQ(ready.kernel.get_info<questions::preferred_work_group_size_multiple>(ready.host),
              32U);
    EXPECT_EQ(ready.kernel.get_info<questions::max_sub_group_size>(ready.host), 32U);
}

TEST(Medium_Kernel, SY_IN_MODE(KnowsItsBundle))
{
    const ReadyKernel ready;
    EXPECT_EQ(ready.kernel.get_context(), ready.owner);
    EXPECT_EQ(ready.kernel.get_backend(), ready.host.get_backend());
    const sycl::kernel same = ready.kernel.get_kernel_bundle().get_kernel<TypedKernel>();
    EXPECT_EQ(same, ready.kernel);
    EXPECT_EQ(std::hash<sycl::kernel>()(same), std::hash<sycl::kernel>()(ready.kernel));
}
