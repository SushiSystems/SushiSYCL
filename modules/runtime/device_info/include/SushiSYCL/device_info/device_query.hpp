/**************************************************************************/
/* device_query.hpp                                                       */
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
 * @file device_query.hpp
 * @brief Declares the typed keys of device queries and the values that answer them.
 * @author Mustafa Garip
 * @see modules/runtime/device_info/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace SushiSYCL::Runtime
{
    /// @brief Holds an answer in the form that crosses from a plugin to the runtime.
    using DeviceValue = std::variant<bool, std::uint64_t, std::string, std::vector<std::uint64_t>,
                                     std::vector<std::byte>>;

    /**
     * @brief Names one query and the type of its answer.
     *
     * Two keys of one name are the same query in every binary of the process. A module that adds a
     * query declares its key itself.
     *
     * @tparam Value An alternative of `DeviceValue`, or an enumeration.
     */
    template <typename Value>
    class DeviceQuery final
    {
        public:
            /// @brief Names the query @p name, a string literal.
            explicit constexpr DeviceQuery(std::string_view name) noexcept : name_(name)
            {
            }

            /// @brief Returns the name of the query.
            [[nodiscard]] constexpr std::string_view name() const noexcept
            {
                return name_;
            }

            /// @brief Returns @p value in the form that crosses the plugin's boundary.
            [[nodiscard]] static DeviceValue encode(Value value)
            {
                if constexpr (std::is_enum_v<Value>)
                {
                    return static_cast<std::uint64_t>(value);
                }
                else
                {
                    return DeviceValue(std::in_place_type<Value>, std::move(value));
                }
            }

            /// @brief Returns the answer @p value holds, or nothing when it is of another type.
            [[nodiscard]] static std::optional<Value> decode(DeviceValue value)
            {
                using Stored = std::conditional_t<std::is_enum_v<Value>, std::uint64_t, Value>;
                Stored* const stored = std::get_if<Stored>(&value);
                if (stored == nullptr)
                {
                    return std::nullopt;
                }
                return static_cast<Value>(std::move(*stored));
            }

        private:
            std::string_view name_;
    };
} // namespace SushiSYCL::Runtime
