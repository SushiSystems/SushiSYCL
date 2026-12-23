/**************************************************************************/
/* device.hpp                                                             */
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
 * @file device.hpp
 * @brief Declares a device a backend found.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <memory>
#include <optional>
#include <string_view>
#include <utility>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/device_info/device_query.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Answers what one device is and opens it; any thread may call it.
    class Device
    {
        public:
            virtual ~Device() = default;

            /// @brief Returns the answer to the query named @p name, or nothing for one the device
            /// does not know.
            [[nodiscard]] virtual std::optional<DeviceValue> query(std::string_view name) const = 0;

            /// @brief Opens the device for work.
            /// @pre The context of an earlier call has ended.
            [[nodiscard]] virtual Result<std::unique_ptr<Context>> open_context() = 0;
    };

    /**
     * @brief Returns the answer of @p device to @p query.
     *
     * @return `Status::Unsupported` for a query the device does not know, and
     *         `Status::BackendFailure` for an answer of the wrong type.
     */
    template <typename Value>
    [[nodiscard]] Result<Value> ask(const Device& device, DeviceQuery<Value> query)
    {
        std::optional<DeviceValue> answer = device.query(query.name());
        if (!answer)
        {
            return Status::Unsupported;
        }
        std::optional<Value> value = DeviceQuery<Value>::decode(std::move(*answer));
        if (!value)
        {
            return Status::BackendFailure;
        }
        return std::move(*value);
    }
} // namespace SushiSYCL::Runtime
