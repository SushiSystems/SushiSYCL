/**************************************************************************/
/* test_device.cpp                                                        */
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
 * @file test_device.cpp
 * @brief Tests what a typed question to a device returns for each kind of answer.
 * @author Mustafa Garip
 * @see tests/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/device.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

using namespace SushiSYCL;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Answers `units` with 80 and knows nothing else.
    class UnitsDevice final : public Device
    {
        public:
            std::optional<DeviceValue> query(std::string_view name) const override
            {
                if (name == "units")
                {
                    return DeviceValue(std::uint64_t{80});
                }
                return std::nullopt;
            }

            Result<std::unique_ptr<Context>> open_context() override
            {
                return Status::Unsupported;
            }
    };
} // namespace

TEST(Small_Device, ReturnsTheAnswerToAQueryItKnows)
{
    const Result<std::uint64_t> units = ask(UnitsDevice(), DeviceQuery<std::uint64_t>("units"));
    ASSERT_TRUE(units);
    EXPECT_EQ(units.value(), 80U);
}

TEST(Small_Device, ReportsAQueryItDoesNotKnowAsUnsupported)
{
    EXPECT_EQ(ask(UnitsDevice(), DeviceQuery<bool>("fp16")).status(), Status::Unsupported);
}

TEST(Small_Device, ReportsAnAnswerOfTheWrongTypeAsABackendFailure)
{
    EXPECT_EQ(ask(UnitsDevice(), DeviceQuery<std::string>("units")).status(),
              Status::BackendFailure);
}
