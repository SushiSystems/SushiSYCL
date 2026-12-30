/**************************************************************************/
/* test_identity_descriptors.cpp                                          */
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
 * @file test_identity_descriptors.cpp
 * @brief Tests that the descriptors ask by the runtime's names and that the host has no answer.
 * @author Mustafa Garip
 * @see tests/extension/intel_descriptors/README.md
 */

#include <SushiSYCL/intel_descriptors/identity_descriptors.hpp>

#include <gtest/gtest.h>

#include <regex>
#include <string>

#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>

#include "gpu_device_test.hpp"
#include "missing_answer.hpp"

namespace descriptors = sycl::ext::intel::info::device;

static_assert(SushiSYCL::Runtime::K_PCI_ADDRESS.name() == descriptors::pci_address::K_QUERY);
static_assert(SushiSYCL::Runtime::K_DEVICE_UUID.name() == descriptors::uuid::K_QUERY);
static_assert(SushiSYCL::Runtime::K_PCI_DEVICE_ID.name() == descriptors::device_id::K_QUERY);

TEST(Medium_IdentityDescriptors, NeedTheirAspects)
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    EXPECT_FALSE(cpu.has(sycl::aspect::ext_intel_pci_address));
    EXPECT_FALSE(cpu.has(sycl::aspect::ext_intel_device_info_uuid));
    EXPECT_FALSE(cpu.has(sycl::aspect::ext_intel_device_id));
    EXPECT_EQ(refusal_of<descriptors::pci_address>(), sycl::errc::feature_not_supported);
    EXPECT_EQ(refusal_of<descriptors::uuid>(), sycl::errc::feature_not_supported);
    EXPECT_EQ(refusal_of<descriptors::device_id>(), sycl::errc::feature_not_supported);
}

/// @brief Asks the GPU of the machine.
using Large_IdentityDescriptors = DescriptorChecks::GpuDeviceTest;

TEST_F(Large_IdentityDescriptors, WriteThePciAddressWithDomainBusSlotAndFunction)
{
    ASSERT_TRUE(device().has(sycl::aspect::ext_intel_pci_address));
    const std::string address = device().get_info<descriptors::pci_address>();
    EXPECT_TRUE(std::regex_match(address,
                                 std::regex("[0-9a-f]{4}:[0-9a-f]{2}:[0-9a-f]{2}\\.[0-7]")))
        << address;
}
