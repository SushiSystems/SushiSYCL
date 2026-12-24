/**************************************************************************/
/* gpu_device.hpp                                                         */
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
 * @file gpu_device.hpp
 * @brief Declares the device a GPU plugin lists.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string_view>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_info/device_facts.hpp>
#include <SushiSYCL/gpu_driver/gpu_driver.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Opens the device and returns the driver that speaks to it.
    using DriverOpener = std::function<Result<std::unique_ptr<GpuDriver>>()>;

    /// @brief Holds, for each question whose answer changes, the call that asks the driver again.
    using LiveAnswers =
        std::map<std::string_view, std::function<std::optional<Runtime::DeviceValue>()>>;

    /// @brief Answers from facts read once, but for the live answers, and opens the device over its
    /// vendor's driver.
    class GpuDevice final : public Runtime::Device
    {
        public:
            /// @brief Answers @p live_answers and @p facts and opens the device through @p open.
            GpuDevice(Runtime::DeviceFacts facts, DriverOpener open, LiveAnswers live_answers = {});

            [[nodiscard]] std::optional<Runtime::DeviceValue>
            query(std::string_view name) const override;
            [[nodiscard]] Result<std::unique_ptr<Runtime::Context>> open_context() override;

        private:
            Runtime::DeviceFacts facts_;
            DriverOpener open_;
            LiveAnswers live_answers_;
    };
} // namespace SushiSYCL::GpuBackend
