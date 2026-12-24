/**************************************************************************/
/* test_driver_modules.cpp                                                */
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
 * @file test_driver_modules.cpp
 * @brief Tests what is told about a kernel.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_modules.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiLog/log/log_capture.hpp>

#include "fake_vendor.hpp"

using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Result;
using SushiSYCL::Status;

namespace
{
    /// @brief Loads nothing beside what the shared modules do.
    class FakeModules final : public SushiSYCL::CudaInterface::DriverModules<FakeVendor>
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit FakeModules(std::shared_ptr<const FakeDevice> device) noexcept
                : DriverModules(std::move(device))
            {
            }

            [[nodiscard]] std::vector<CodeBytes>
            usable_code(const SushiSYCL::DeviceImage::Image& /*image*/) const override
            {
                return {};
            }

            [[nodiscard]] Result<ModuleHandle> load_module(CodeBytes /*code*/) override
            {
                return Status::Unsupported;
            }

            [[nodiscard]] std::optional<std::size_t> argument_size(FunctionHandle /*function*/) override
            {
                return std::nullopt;
            }
    };
} // namespace

TEST_F(Small_CudaInterface, KernelTellsHowLargeItsGroupsMayBe)
{
    FakeModules modules(device_);
    const auto facts = modules.describe(FunctionHandle{});
    ASSERT_TRUE(facts);
    EXPECT_EQ(facts.value().largest_group, 640U);
    EXPECT_EQ(facts.value().private_bytes, 16U);
    EXPECT_EQ(facts.value().largest_sub_group, 0U);
}

TEST_F(Small_CudaInterface, KernelTheDriverRefusesToDescribeHasNoFacts)
{
    FakeModules modules(device_);
    fake_record().failures["func_get_attribute"] = 700;
    const SushiLog::LogCapture capture;

    EXPECT_EQ(modules.describe(FunctionHandle{}).status(), Status::KernelFault);
}
