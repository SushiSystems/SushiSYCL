/**************************************************************************/
/* atomic_integer.hpp                                                     */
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
 * @file atomic_integer.hpp
 * @brief Declares what an atomic_ref does with an integer.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/atomics/atomic_number.hpp>
#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/current_target/current_target.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts with an integer and combines its bits, each in one step.
    /// @tparam Value An integer of 4 or 8 bytes.
    template <typename Value, sycl::memory_order Order, sycl::memory_scope Scope,
              sycl::access::address_space Space>
    class AtomicInteger : public AtomicNumber<Value, Order, Scope, Space>
    {
            using Number = AtomicNumber<Value, Order, Scope, Space>;

        public:
            /// @brief Keeps the bits @p operand has too.
            /// @return The value the object had, here and below.
            Value fetch_and(Value operand, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return CurrentTarget::atomic_and(this->address(), operand,
                                                 Number::how(order, scope));
            }

            /// @brief Adds the bits of @p operand.
            Value fetch_or(Value operand, sycl::memory_order order = Order,
                           sycl::memory_scope scope = Scope) const noexcept
            {
                return CurrentTarget::atomic_or(this->address(), operand,
                                                Number::how(order, scope));
            }

            /// @brief Turns over the bits of @p operand.
            Value fetch_xor(Value operand, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return CurrentTarget::atomic_xor(this->address(), operand,
                                                 Number::how(order, scope));
            }

            /// @brief Adds 1 and returns the sum.
            Value operator++() const noexcept
            {
                return *this += Value{1};
            }

            /// @brief Adds 1 and returns the value the object had.
            Value operator++(int) const noexcept
            {
                return this->fetch_add(Value{1});
            }

            /// @brief Takes 1 away and returns the difference.
            Value operator--() const noexcept
            {
                return *this -= Value{1};
            }

            /// @brief Takes 1 away and returns the value the object had.
            Value operator--(int) const noexcept
            {
                return this->fetch_sub(Value{1});
            }

            /// @brief Keeps the bits @p operand has too and returns the result.
            Value operator&=(Value operand) const noexcept
            {
                return fetch_and(operand) & operand;
            }

            /// @brief Adds the bits of @p operand and returns the result.
            Value operator|=(Value operand) const noexcept
            {
                return fetch_or(operand) | operand;
            }

            /// @brief Turns over the bits of @p operand and returns the result.
            Value operator^=(Value operand) const noexcept
            {
                return fetch_xor(operand) ^ operand;
            }

        protected:
            using Number::Number;
    };
} // namespace SushiSYCL::Api
