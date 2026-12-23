/**************************************************************************/
/* atomic_object.hpp                                                      */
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
 * @file atomic_object.hpp
 * @brief Declares what an atomic_ref does with an object of any type.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_order_traits.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/target_contract/atomic_access.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Reads, writes and exchanges the value of an object it refers to.
     *
     * @tparam Value A number of 4 or 8 bytes or a pointer.
     */
    template <typename Value, sycl::memory_order Order, sycl::memory_scope Scope,
              sycl::access::address_space Space>
    class AtomicObject
    {
        public:
            using value_type = Value;

            static constexpr std::size_t required_alignment = sizeof(Value);
            static constexpr bool is_always_lock_free = true;
            static constexpr sycl::memory_order default_read_order =
                sycl::memory_order_traits<Order>::read_order;
            static constexpr sycl::memory_order default_write_order =
                sycl::memory_order_traits<Order>::write_order;
            static constexpr sycl::memory_order default_read_modify_write_order = Order;
            static constexpr sycl::memory_scope default_scope = Scope;

            /// @brief Returns whether the operations take no lock, which holds on every device.
            [[nodiscard]] bool is_lock_free() const noexcept
            {
                return is_always_lock_free;
            }

            /// @brief Gives the object the value @p operand.
            void store(Value operand, sycl::memory_order order = default_write_order,
                       sycl::memory_scope scope = default_scope) const noexcept
            {
                CurrentTarget::atomic_store(address_, operand, how(order, scope));
            }

            /// @brief Returns the value of the object.
            [[nodiscard]] Value load(sycl::memory_order order = default_read_order,
                                     sycl::memory_scope scope = default_scope) const noexcept
            {
                return CurrentTarget::atomic_load(address_, how(order, scope));
            }

            /// @brief Returns the value of the object.
            operator Value() const noexcept
            {
                return load();
            }

            /// @brief Gives the object the value @p operand and returns the one it had.
            Value exchange(Value operand,
                           sycl::memory_order order = default_read_modify_write_order,
                           sycl::memory_scope scope = default_scope) const noexcept
            {
                return CurrentTarget::atomic_exchange(address_, operand, how(order, scope));
            }

            /**
             * @brief Gives the object the value @p desired if it has the bytes of @p expected.
             *
             * @param expected Receives the object's value when that is another one.
             * @param failure Is the order of the read in that case.
             * @return Whether the object was changed.
             */
            bool compare_exchange_strong(Value& expected, Value desired, sycl::memory_order success,
                                         sycl::memory_order failure,
                                         sycl::memory_scope scope = default_scope) const noexcept
            {
                return CurrentTarget::atomic_compare_exchange(
                    address_, expected, desired, how(success, scope),
                    static_cast<MemoryOrder>(read_part_of(failure)));
            }

            /// @brief Does the same with one order.
            bool compare_exchange_strong(Value& expected, Value desired,
                                         sycl::memory_order order = default_read_modify_write_order,
                                         sycl::memory_scope scope = default_scope) const noexcept
            {
                return compare_exchange_strong(expected, desired, order, order, scope);
            }

            /// @brief Does the same; here it fails only for another value.
            bool compare_exchange_weak(Value& expected, Value desired, sycl::memory_order success,
                                       sycl::memory_order failure,
                                       sycl::memory_scope scope = default_scope) const noexcept
            {
                return compare_exchange_strong(expected, desired, success, failure, scope);
            }

            /// @brief Does the same with one order.
            bool compare_exchange_weak(Value& expected, Value desired,
                                       sycl::memory_order order = default_read_modify_write_order,
                                       sycl::memory_scope scope = default_scope) const noexcept
            {
                return compare_exchange_strong(expected, desired, order, order, scope);
            }

        protected:
            /// @brief Refers to @p object.
            explicit AtomicObject(Value& object) noexcept : address_(&object)
            {
            }

            /// @brief Returns the address of the object.
            [[nodiscard]] Value* address() const noexcept
            {
                return address_;
            }

            /// @brief Returns what the target is told about one operation.
            [[nodiscard]] static constexpr AtomicAccess how(sycl::memory_order order,
                                                            sycl::memory_scope scope) noexcept
            {
                return {static_cast<MemoryOrder>(order), static_cast<MemoryScope>(scope),
                        static_cast<MemorySpace>(Space)};
            }

        private:
            /// @brief Returns the order a read takes in place of @p order.
            [[nodiscard]] static constexpr sycl::memory_order
            read_part_of(sycl::memory_order order) noexcept
            {
                if (order == sycl::memory_order::release)
                {
                    return sycl::memory_order::relaxed;
                }
                return order == sycl::memory_order::acq_rel ? sycl::memory_order::acquire : order;
            }

            Value* address_;
    };
} // namespace SushiSYCL::Api
