/**************************************************************************/
/* test_backend_devices.cpp                                               */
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
 * @file test_backend_devices.cpp
 * @brief Tests that every device a backend finds is listed with its architecture.
 * @author Mustafa Garip
 * @see tests/applications/sushisycl_cxx/README.md
 */

#include "backend_devices.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/device_architecture/architecture_query.hpp>

namespace Runtime = SushiSYCL::Runtime;

using SushiSYCL::Compiler::BackendDevices;
using SushiSYCL::Compiler::MachineDevice;

namespace
{
    /// @brief A device that knows its architecture, or knows nothing.
    class NumberedDevice final : public Runtime::Device
    {
        public:
            /// @brief Answers with @p architecture.
            explicit NumberedDevice(std::optional<std::uint64_t> architecture)
                : architecture_(architecture)
            {
            }

            std::optional<Runtime::DeviceValue> query(std::string_view name) const override
            {
                return architecture_ && name == Runtime::K_DEVICE_ARCHITECTURE.name()
                           ? std::optional<Runtime::DeviceValue>(*architecture_)
                           : std::nullopt;
            }

            SushiSYCL::Result<std::unique_ptr<Runtime::Context>> open_context() override
            {
                return SushiSYCL::Status::Unsupported;
            }

        private:
            std::optional<std::uint64_t> architecture_;
    };

    /// @brief A backend with one platform per list of architectures.
    class NumberedBackend final : public Runtime::Backend
    {
        public:
            /// @brief Finds a platform for each of @p platforms.
            explicit NumberedBackend(
                std::vector<std::vector<std::optional<std::uint64_t>>> platforms)
                : platforms_(std::move(platforms))
            {
            }

            std::string_view name() const noexcept override
            {
                return "numbered";
            }

            std::uint32_t number() const noexcept override
            {
                return 0;
            }

            std::vector<Runtime::Platform> find_platforms() override
            {
                std::vector<Runtime::Platform> found;
                for (const auto& architectures : platforms_)
                {
                    Runtime::Platform& platform = found.emplace_back();
                    for (const std::optional<std::uint64_t> architecture : architectures)
                    {
                        platform.devices.push_back(std::make_unique<NumberedDevice>(architecture));
                    }
                }
                return found;
            }

        private:
            std::vector<std::vector<std::optional<std::uint64_t>>> platforms_;
    };

    /// @brief A source with one backend of three devices on two platforms.
    class NumberedSource final : public Runtime::BackendSource
    {
        public:
            std::vector<std::unique_ptr<Runtime::Backend>> load() override
            {
                std::vector<std::unique_ptr<Runtime::Backend>> backends;
                backends.emplace_back(std::make_unique<NumberedBackend>(
                    std::vector<std::vector<std::optional<std::uint64_t>>>{{11, std::nullopt},
                                                                           {12}}));
                return backends;
            }
    };
} // namespace

TEST(Small_BackendDevices, ListsTheDevicesOfEveryPlatformWithTheirBackend)
{
    NumberedSource source;
    const std::vector<MachineDevice> devices = BackendDevices(source).list();

    ASSERT_EQ(devices.size(), 3U);
    EXPECT_EQ(devices[0].backend, "numbered");
    EXPECT_EQ(devices[0].architecture, 11U);
    EXPECT_EQ(devices[1].architecture, 0U);
    EXPECT_EQ(devices[2].architecture, 12U);
}
