/**************************************************************************/
/* device_facts.hpp                                                       */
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
 * @file device_facts.hpp
 * @brief Declares a table of device answers that never change.
 * @author Mustafa Garip
 * @see modules/runtime/device_info/README.md
 */

#pragma once

#include <map>
#include <optional>
#include <string_view>
#include <utility>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Holds the answers a backend knows when it finds a device.
    class DeviceFacts final
    {
        public:
            /// @brief Answers @p query with @p value from now on.
            /// @return This table, so that calls chain.
            template <typename Value>
            DeviceFacts& set(DeviceQuery<Value> query, Value value)
            {
                values_.insert_or_assign(query.name(),
                                         DeviceQuery<Value>::encode(std::move(value)));
                return *this;
            }

            /// @brief Returns the answer to the query named @p name, or nothing without one.
            [[nodiscard]] std::optional<DeviceValue> find(std::string_view name) const;

        private:
            std::map<std::string_view, DeviceValue> values_;
    };
} // namespace SushiSYCL::Runtime
