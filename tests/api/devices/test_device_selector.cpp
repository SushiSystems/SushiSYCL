/**************************************************************************/
/* test_device_selector.cpp                                               */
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
 * @file test_device_selector.cpp
 * @brief Tests which devices the selectors of SYCL accept.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/device_selector.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/exceptions/exception.hpp>

using sycl::aspect;
using sycl::device;

namespace
{
    /// @brief Returns the device of the host backend.
    device a_cpu()
    {
        return device::get_devices(sycl::info::device_type::cpu).front();
    }
} // namespace

TEST(Medium_DeviceSelector, FindsTheDefaultDeviceAndACpu)
{
    EXPECT_EQ(device(sycl::default_selector_v), device());
    EXPECT_TRUE(device(sycl::cpu_selector_v).is_cpu());
}

TEST(Medium_DeviceSelector, RefusesACpuWhereAnotherProcessorIsWanted)
{
    EXPECT_LT(sycl::gpu_selector_v(a_cpu()), 0);
    EXPECT_LT(sycl::accelerator_selector_v(a_cpu()), 0);
}

TEST(Medium_DeviceSelector, WantsEveryAspectItIsMadeWithAndNoRefusedOne)
{
    EXPECT_GE(sycl::aspect_selector(aspect::cpu, aspect::fp64)(a_cpu()), 0);
    EXPECT_GE((sycl::aspect_selector<aspect::cpu, aspect::fp64>()(a_cpu())), 0);
    EXPECT_LT(sycl::aspect_selector(aspect::cpu, aspect::image)(a_cpu()), 0);
    EXPECT_LT(sycl::aspect_selector({aspect::cpu}, {aspect::fp64})(a_cpu()), 0);
}
