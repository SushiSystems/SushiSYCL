/**************************************************************************/
/* offering_device.hpp                                                    */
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
 * @file offering_device.hpp
 * @brief Provides a device whose context has one capability of the test's.
 * @author Mustafa Garip
 * @see tests/extension/offering_device.hpp/README.md
 */

#pragma once

#include <memory>
#include <optional>
#include <string_view>
#include <utility>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_info/device_facts.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/status/result.hpp>

/// @brief Answers from a table and opens a recording context.
/// @tparam Capability Is the interface the context gets.
template <typename Capability>
class OfferingDevice final : public SushiSYCL::Runtime::Device
{
    public:
        /// @brief Answers @p facts and offers @p capability, which outlives it, unless it is null.
        OfferingDevice(SushiSYCL::Runtime::DeviceFacts facts, Capability* capability)
            : facts_(std::move(facts)), capability_(capability)
        {
        }

        std::optional<SushiSYCL::Runtime::DeviceValue> query(std::string_view name) const override
        {
            return facts_.find(name);
        }

        SushiSYCL::Result<std::unique_ptr<SushiSYCL::Runtime::Context>> open_context() override
        {
            auto context = std::make_unique<SushiSYCL::RecordingBackend::RecordingContext>();
            if (capability_ != nullptr)
            {
                context->template offer<Capability>(*capability_);
            }
            return std::unique_ptr<SushiSYCL::Runtime::Context>(std::move(context));
        }

    private:
        SushiSYCL::Runtime::DeviceFacts facts_;
        Capability* capability_;
};
