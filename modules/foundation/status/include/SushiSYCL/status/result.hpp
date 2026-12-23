/**************************************************************************/
/* result.hpp                                                             */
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
 * @file result.hpp
 * @brief Declares `Result`, a value or the status that says why there is none.
 * @author Mustafa Garip
 * @see modules/foundation/status/README.md
 */

#pragma once

#include <exception>
#include <type_traits>
#include <utility>
#include <variant>

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL
{
    /**
     * @brief Holds a value, or the failure that took its place.
     *
     * Asking for the value of a failed result, or building one from `Status::Ok`, ends the program.
     *
     * @tparam Value An object type other than `Status`; it may be movable only.
     */
    template <typename Value>
    class [[nodiscard]] Result final
    {
            static_assert(std::is_object_v<Value> && !std::is_same_v<Value, Status>);

        public:
            /// @brief Holds @p value.
            Result(Value value) : content_(std::in_place_index<1>, std::move(value))
            {
            }

            /// @brief Holds the failure @p failure.
            Result(Status failure) noexcept : content_(std::in_place_index<0>, failure)
            {
                if (failure == Status::Ok)
                {
                    std::terminate();
                }
            }

            /// @brief Returns whether there is a value.
            [[nodiscard]] bool has_value() const noexcept
            {
                return content_.index() == 1;
            }

            /// @brief Returns whether there is a value.
            [[nodiscard]] explicit operator bool() const noexcept
            {
                return has_value();
            }

            /// @brief Returns `Status::Ok` with a value and the failure without one.
            Status status() const noexcept
            {
                return has_value() ? Status::Ok : std::get<0>(content_);
            }

            /// @brief Returns the value.
            /// @pre has_value()
            [[nodiscard]] Value& value() & noexcept
            {
                return std::get<1>(content_);
            }

            /// @brief Returns the value.
            /// @pre has_value()
            [[nodiscard]] const Value& value() const& noexcept
            {
                return std::get<1>(content_);
            }

            /// @brief Moves the value out.
            /// @pre has_value()
            [[nodiscard]] Value&& value() && noexcept
            {
                return std::get<1>(std::move(content_));
            }

        private:
            std::variant<Status, Value> content_;
    };
} // namespace SushiSYCL
