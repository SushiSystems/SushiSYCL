/**************************************************************************/
/* host_atomics.hpp                                                       */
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
 * @file host_atomics.hpp
 * @brief Declares the atomic operations of kernels on the CPU.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_host/native_order.hpp>

namespace SushiSYCL::TargetHost
{
    /**
     * @brief Changes one object at a time as every thread of the process sees it.
     *
     * All memory of the host is one, so the scope and the memory of an access make no difference.
     */
    struct HostAtomics
    {
            /// @brief Returns the value of the object.
            template <typename Value>
            [[nodiscard]] static Value atomic_load(const Value* address, AtomicAccess how) noexcept
            {
                Value value;
                __atomic_load(address, &value, native_order(how.order));
                return value;
            }

            /// @brief Gives the object the value @p value.
            template <typename Value>
            static void atomic_store(Value* address, Value value, AtomicAccess how) noexcept
            {
                __atomic_store(address, &value, native_order(how.order));
            }

            /// @brief Gives the object the value @p value and returns the one it had.
            template <typename Value>
            static Value atomic_exchange(Value* address, Value value, AtomicAccess how) noexcept
            {
                Value before;
                __atomic_exchange(address, &value, &before, native_order(how.order));
                return before;
            }

            /**
             * @brief Gives the object the value @p desired if it has the bytes of @p expected.
             *
             * @param expected Receives the object's value when that is another one.
             * @param failure Is the order of the read in that case.
             * @return Whether the object was changed.
             */
            template <typename Value>
            static bool atomic_compare_exchange(Value* address, Value& expected, Value desired,
                                                AtomicAccess how, MemoryOrder failure) noexcept
            {
                return __atomic_compare_exchange(address, &expected, &desired, false,
                                                 native_order(how.order), native_order(failure));
            }

            /// @brief Adds @p addend to a number or moves a pointer by @p addend bytes.
            /// @return The value the object had, here and below.
            template <typename Value, typename Addend>
            static Value atomic_add(Value* address, Addend addend, AtomicAccess how) noexcept
            {
                return __atomic_fetch_add(address, addend, native_order(how.order));
            }

            /// @brief Gives the object @p other when that is smaller.
            template <typename Value>
            static Value atomic_min(Value* address, Value other, AtomicAccess how) noexcept
            {
                return replace(address, how,
                               [other](Value value)
                               {
                                   return other < value ? other : value;
                               });
            }

            /// @brief Gives the object @p other when that is larger.
            template <typename Value>
            static Value atomic_max(Value* address, Value other, AtomicAccess how) noexcept
            {
                return replace(address, how,
                               [other](Value value)
                               {
                                   return value < other ? other : value;
                               });
            }

            /// @brief Keeps the bits @p other has too.
            template <typename Value>
            static Value atomic_and(Value* address, Value other, AtomicAccess how) noexcept
            {
                static_assert(std::is_integral_v<Value>, "Bits are combined in integers.");
                return __atomic_fetch_and(address, other, native_order(how.order));
            }

            /// @brief Adds the bits of @p other.
            template <typename Value>
            static Value atomic_or(Value* address, Value other, AtomicAccess how) noexcept
            {
                static_assert(std::is_integral_v<Value>, "Bits are combined in integers.");
                return __atomic_fetch_or(address, other, native_order(how.order));
            }

            /// @brief Turns over the bits of @p other.
            template <typename Value>
            static Value atomic_xor(Value* address, Value other, AtomicAccess how) noexcept
            {
                static_assert(std::is_integral_v<Value>, "Bits are combined in integers.");
                return __atomic_fetch_xor(address, other, native_order(how.order));
            }

        private:
            /// @brief Gives the object what @p next returns for its value, as one step.
            template <typename Value, typename Next>
            static Value replace(Value* address, AtomicAccess how, Next next) noexcept
            {
                Value value;
                __atomic_load(address, &value, __ATOMIC_RELAXED);
                while (!atomic_compare_exchange(address, value, next(value), how,
                                                MemoryOrder::Relaxed))
                {
                    // The failed exchange has read the new value.
                }
                return value;
            }
    };
} // namespace SushiSYCL::TargetHost
