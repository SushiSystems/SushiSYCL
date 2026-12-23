/**************************************************************************/
/* partial_value.hpp                                                      */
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
 * @file partial_value.hpp
 * @brief Declares what some work-items have combined so far.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <new>

namespace SushiSYCL::Api
{
    /// @brief Holds a value that began as an identity.
    template <typename Value>
    class SeededPartial final
    {
        public:
            /// @brief Holds @p identity.
            explicit constexpr SeededPartial(const Value& identity) : value_(identity)
            {
            }

            /// @brief Combines @p value into this one.
            template <typename Combine>
            constexpr void add(const Combine& combine, const Value& value)
            {
                value_ = static_cast<Value>(combine(value_, value));
            }

            /// @brief Combines @p later into this one.
            template <typename Combine>
            constexpr void merge(const Combine& combine, const SeededPartial& later)
            {
                add(combine, later.value_);
            }

            /// @brief Writes this value to @p variable, or combines it into what is there.
            template <typename Combine>
            constexpr void finish(const Combine& combine, Value& variable, bool starts_over) const
            {
                variable = starts_over ? value_ : static_cast<Value>(combine(variable, value_));
            }

        private:
            Value value_;
    };

    /// @brief Holds a value once there is one, for an operator without a known identity.
    template <typename Value>
    class OptionalPartial final
    {
        public:
            /// @brief Holds nothing.
            OptionalPartial() = default;

            /// @brief Combines @p value into this one, or takes it as the first.
            template <typename Combine>
            void add(const Combine& combine, const Value& value)
            {
                if (has_value_)
                {
                    this->value() = static_cast<Value>(combine(this->value(), value));
                }
                else
                {
                    ::new (static_cast<void*>(bytes_)) Value(value);
                    has_value_ = true;
                }
            }

            /// @brief Combines @p later into this one, when it holds a value.
            template <typename Combine>
            void merge(const Combine& combine, const OptionalPartial& later)
            {
                if (later.has_value_)
                {
                    add(combine, later.value());
                }
            }

            /// @brief Combines this value, when there is one, into @p variable.
            template <typename Combine>
            void finish(const Combine& combine, Value& variable, bool /*starts_over*/) const
            {
                if (has_value_)
                {
                    variable = static_cast<Value>(combine(variable, value()));
                }
            }

        private:
            /// @brief Returns the value, which is there.
            [[nodiscard]] Value& value() noexcept
            {
                return *std::launder(reinterpret_cast<Value*>(bytes_));
            }

            /// @brief Returns the value, which is there.
            [[nodiscard]] const Value& value() const noexcept
            {
                return *std::launder(reinterpret_cast<const Value*>(bytes_));
            }

            alignas(Value) unsigned char bytes_[sizeof(Value)] = {};
            bool has_value_ = false;
    };
} // namespace SushiSYCL::Api
