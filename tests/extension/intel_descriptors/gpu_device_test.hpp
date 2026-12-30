/**************************************************************************/
/* gpu_device_test.hpp                                                    */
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
 * @file gpu_device_test.hpp
 * @brief Declares the fixture of the tests that ask the GPU of the machine.
 * @author Mustafa Garip
 * @see tests/extension/intel_descriptors/README.md
 */

#pragma once

#include <gtest/gtest.h>

#include <SushiSYCL/devices/device.hpp>

namespace DescriptorChecks
{
    /// @brief Holds the default device, and skips the test where it is no GPU.
    class GpuDeviceTest : public testing::Test
    {
        protected:
            void SetUp() override
            {
                if (!device_.is_gpu())
                {
                    GTEST_SKIP() << "the default device is no GPU";
                }
            }

            /// @brief Returns the device the test asks.
            [[nodiscard]] const sycl::device& device() const
            {
                return device_;
            }

        private:
            sycl::device device_;
    };
} // namespace DescriptorChecks
