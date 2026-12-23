/**************************************************************************/
/* atomic_number.hpp                                                      */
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
 * @file atomic_number.hpp
 * @brief Declares what an atomic_ref does with a number.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/atomics/atomic_object.hpp>
#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/current_target/current_target.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns @p left plus @p right; an integer wraps around.
    template <typename Number>
    [[nodiscard]] constexpr Number wrapped_sum(Number left, Number right) noexcept
    {
        if constexpr (std::is_integral_v<Number>)
        {
            using Bits = std::make_unsigned_t<Number>;
            return static_cast<Number>(
                static_cast<Bits>(static_cast<Bits>(left) + static_cast<Bits>(right)));
        }
        else
        {
            return left + right;
        }
    }

    /// @brief Returns what @p number adds up to 0 with; an integer wraps around.
    template <typename Number>
    [[nodiscard]] constexpr Number negated(Number number) noexcept
    {
        if constexpr (std::is_integral_v<Number>)
        {
            using Bits = std::make_unsigned_t<Number>;
            return static_cast<Number>(static_cast<Bits>(Bits{0} - static_cast<Bits>(number)));
        }
        else
        {
            return -number;
        }
    }

    /// @brief Adds to a number and compares it, each in one step.
    /// @tparam Value An integer or a floating-point number of 4 or 8 bytes.
    template <typename Value, sycl::memory_order Order, sycl::memory_scope Scope,
              sycl::access::address_space Space>
    class AtomicNumber : public AtomicObject<Value, Order, Scope, Space>
    {
            using Object = AtomicObject<Value, Order, Scope, Space>;

        public:
            using difference_type = Value;

            /// @brief Adds @p operand.
            /// @return The value the object had, here and below.
            Value fetch_add(Value operand, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return CurrentTarget::atomic_add(this->address(), operand,
                                                 Object::how(order, scope));
            }

            /// @brief Takes @p operand away.
            Value fetch_sub(Value operand, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return fetch_add(negated(operand), order, scope);
            }

            /// @brief Gives the object @p operand when that is smaller.
            Value fetch_min(Value operand, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return CurrentTarget::atomic_min(this->address(), operand,
                                                 Object::how(order, scope));
            }

            /// @brief Gives the object @p operand when that is larger.
            Value fetch_max(Value operand, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return CurrentTarget::atomic_max(this->address(), operand,
                                                 Object::how(order, scope));
            }

            /// @brief Adds @p operand and returns the sum.
            Value operator+=(Value operand) const noexcept
            {
                return wrapped_sum(fetch_add(operand), operand);
            }

            /// @brief Takes @p operand away and returns the difference.
            Value operator-=(Value operand) const noexcept
            {
                return wrapped_sum(fetch_sub(operand), negated(operand));
            }

        protected:
            using Object::Object;
    };
} // namespace SushiSYCL::Api
