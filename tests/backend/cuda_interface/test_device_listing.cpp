/**************************************************************************/
/* test_device_listing.cpp                                                */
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
 * @file test_device_listing.cpp
 * @brief Tests how many devices a driver lists, and why none.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/device_listing.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiLog/log/log_calls.hpp>
#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/logging/sushisycl_log_project.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::CudaInterface::count_devices;

namespace
{
    /// @brief Captures what the module logs, from the level an empty list is told at.
    class ListingCapture final
    {
        public:
            /// @brief Lowers the level of the module.
            ListingCapture()
            {
                SushiLog::set_log_level(K_CATEGORY, SushiLog::LogLevel::Info);
            }

            ListingCapture(const ListingCapture&) = delete;
            ListingCapture& operator=(const ListingCapture&) = delete;
            ListingCapture(ListingCapture&&) = delete;
            ListingCapture& operator=(ListingCapture&&) = delete;

            /// @brief Puts the level back.
            ~ListingCapture()
            {
                SushiLog::set_log_level(K_CATEGORY, SushiLog::LogLevel::Warn);
            }

            /// @brief Returns the text of each line so far.
            [[nodiscard]] std::vector<std::string> lines() const
            {
                std::vector<std::string> lines;
                for (const SushiLog::CapturedRecord& record : capture_.records())
                {
                    lines.push_back(record.message);
                }
                return lines;
            }

        private:
            static constexpr SushiLog::LogCategory K_CATEGORY =
                SushiLog::make_log_category(SushiSYCL::K_SUSHISYCL_LOG_PROJECT, "cuda_interface");

            SushiLog::LogCapture capture_;
    };
} // namespace

TEST_F(Small_CudaInterface, ListingCountsTheDevicesOfTheDriver)
{
    fake_record().device_count = 3;

    EXPECT_EQ(count_devices<FakeVendor>({api_, {}}), 3);
}

TEST_F(Small_CudaInterface, ListingWithoutADriverIsEmptyAndSaysWhy)
{
    const ListingCapture capture;

    EXPECT_EQ(count_devices<FakeVendor>({nullptr, "the library is missing"}), 0);
    const std::vector<std::string> lines = capture.lines();
    ASSERT_EQ(lines.size(), 1U);
    EXPECT_NE(lines[0].find("the library is missing"), std::string::npos);
}

TEST_F(Small_CudaInterface, ListingOfADriverThatDoesNotStartIsEmpty)
{
    fake_record().failures["init"] = 100;
    const ListingCapture capture;

    EXPECT_EQ(count_devices<FakeVendor>({api_, {}}), 0);
    const std::vector<std::string> lines = capture.lines();
    ASSERT_EQ(lines.size(), 1U);
    EXPECT_NE(lines[0].find("ERROR_OF_THE_TEST"), std::string::npos);
}
