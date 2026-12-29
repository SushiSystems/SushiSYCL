/**************************************************************************/
/* matrix_device_test.hpp                                                 */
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
 * @file matrix_device_test.hpp
 * @brief Declares the fixture of the tests that need a device with matrix units.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#pragma once

#include <gtest/gtest.h>

#include <SushiSYCL/matrix/matrix_combinations.hpp>
#include <SushiSYCL/queues/queue.hpp>

namespace MatrixChecks
{
    /// @brief Holds a queue of the default device, and skips the test where it lists no product.
    class MatrixDeviceTest : public testing::Test
    {
        protected:
            void SetUp() override
            {
                using sycl::ext::oneapi::experimental::info::device::matrix_combinations;
                if (queue_.get_device().get_info<matrix_combinations>().empty())
                {
                    GTEST_SKIP() << "the device multiplies no matrices";
                }
            }

            /// @brief Returns the queue the test launches its kernels in.
            [[nodiscard]] sycl::queue& queue()
            {
                return queue_;
            }

        private:
            sycl::queue queue_;
    };
} // namespace MatrixChecks
