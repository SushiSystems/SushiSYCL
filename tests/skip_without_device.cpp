/**************************************************************************/
/* skip_without_device.cpp                                                */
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
 * @file skip_without_device.cpp
 * @brief Skips the tests of a program that should run on a GPU the machine does not have.
 * @author Mustafa Garip
 * @see tests/README.md
 */

#include <gtest/gtest.h>

#include <cstdlib>

#include <SushiSYCL/devices/device.hpp>

namespace
{
    /// @brief Skips every test when `SY_SKIP_WITHOUT_DEVICE` is set and the program sees no device.
    class DeviceOfTheRun final : public testing::Environment
    {
        public:
            void SetUp() override
            {
                if (std::getenv("SY_SKIP_WITHOUT_DEVICE") != nullptr &&
                    sycl::device::get_devices().empty())
                {
                    GTEST_SKIP() << "SY_DEVICE_FILTER leaves no device";
                }
            }
    };

    /// @brief Is owned by GoogleTest.
    [[maybe_unused]] const testing::Environment* const K_DEVICE_OF_THE_RUN =
        testing::AddGlobalTestEnvironment(new DeviceOfTheRun);
} // namespace
