/**************************************************************************/
/* atomic_pointer.hpp                                                     */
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
 * @file atomic_pointer.hpp
 * @brief Declares what an atomic_ref does with a pointer.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/atomics/atomic_object.hpp>
#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/current_target/current_target.hpp>

namespace SushiSYCL::Api
{
    /// @brief Moves a pointer to the elements of an array in one step.
    /// @tparam Value A pointer to objects.
    template <typename Value, sycl::memory_order Order, sycl::memory_scope Scope,
              sycl::access::address_space Space>
    class AtomicPointer : public AtomicObject<Value, Order, Scope, Space>
    {
            using Object = AtomicObject<Value, Order, Scope, Space>;
            static constexpr std::ptrdiff_t K_ELEMENT_SIZE =
                static_cast<std::ptrdiff_t>(sizeof(std::remove_pointer_t<Value>));

        public:
            using difference_type = std::ptrdiff_t;

            /// @brief Moves the pointer @p distance elements on and returns the one it was.
            Value fetch_add(std::ptrdiff_t distance, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return CurrentTarget::atomic_add(this->address(), distance * K_ELEMENT_SIZE,
                                                 Object::how(order, scope));
            }

            /// @brief Moves the pointer @p distance elements back and returns the one it was.
            Value fetch_sub(std::ptrdiff_t distance, sycl::memory_order order = Order,
                            sycl::memory_scope scope = Scope) const noexcept
            {
                return fetch_add(-distance, order, scope);
            }

            /// @brief Moves the pointer @p distance elements on and returns it.
            Value operator+=(std::ptrdiff_t distance) const noexcept
            {
                return fetch_add(distance) + distance;
            }

            /// @brief Moves the pointer @p distance elements back and returns it.
            Value operator-=(std::ptrdiff_t distance) const noexcept
            {
                return fetch_sub(distance) - distance;
            }

            /// @brief Moves the pointer one element on and returns it.
            Value operator++() const noexcept
            {
                return *this += 1;
            }

            /// @brief Moves the pointer one element on and returns the one it was.
            Value operator++(int) const noexcept
            {
                return fetch_add(1);
            }

            /// @brief Moves the pointer one element back and returns it.
            Value operator--() const noexcept
            {
                return *this -= 1;
            }

            /// @brief Moves the pointer one element back and returns the one it was.
            Value operator--(int) const noexcept
            {
                return fetch_sub(1);
            }

        protected:
            using Object::Object;
    };
} // namespace SushiSYCL::Api
