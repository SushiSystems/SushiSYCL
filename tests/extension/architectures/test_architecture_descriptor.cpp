/**************************************************************************/
/* test_architecture_descriptor.cpp                                       */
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
 * @file test_architecture_descriptor.cpp
 * @brief Tests that the host tells its architecture.
 * @author Mustafa Garip
 * @see tests/extension/architectures/README.md
 */

#include <SushiSYCL/architectures/architecture_descriptor.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/target_host/host_architecture.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

TEST(Medium_ArchitectureDescriptor, NamesTheHost)
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    const experimental::architecture host =
        SushiSYCL::Extension::listed_architecture(SushiSYCL::TargetHost::K_HOST_ARCHITECTURE);
    EXPECT_EQ(cpu.get_info<experimental::info::device::architecture>(), host);
    EXPECT_TRUE(cpu.ext_oneapi_architecture_is(host));
    EXPECT_FALSE(cpu.ext_oneapi_architecture_is(experimental::architecture::nvidia_gpu_sm_86));
    EXPECT_FALSE(cpu.ext_oneapi_architecture_is(experimental::arch_category::intel_gpu));
}
