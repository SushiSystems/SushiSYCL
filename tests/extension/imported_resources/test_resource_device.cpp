/**************************************************************************/
/* test_resource_device.cpp                                               */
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
 * @file test_resource_device.cpp
 * @brief Tests which device a resource is imported for.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/resource_device.hpp>

#include <gtest/gtest.h>

#include <vector>

#include "extension/thrown_code.hpp"

using SushiSYCL::Api::DeviceAccess;
using SushiSYCL::Api::resource_device;

TEST(Medium_ResourceDevice, IsOneOfTheContext)
{
    const sycl::device device;
    EXPECT_EQ(resource_device(device, sycl::context(device)), DeviceAccess::handle_of(device));
}

TEST(Medium_ResourceDevice, IsRefusedOutsideTheContext)
{
    const std::vector<sycl::device> devices = sycl::device::get_devices();
    if (devices.size() < 2)
    {
        GTEST_SKIP() << "this machine has one device";
    }
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      static_cast<void>(resource_device(devices[0], sycl::context(devices[1])));
                  }),
              sycl::errc::invalid);
}
