/**************************************************************************/
/* spaced_atomics.hpp                                                     */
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
 * @file spaced_atomics.hpp
 * @brief Declares the atomic operations of a GPU, which names the memory each object is in.
 * @author Mustafa Garip
 * @see modules/device/gpu_builtins/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/memory_space.hpp>

namespace SushiSYCL::GpuBuiltins
{
    /**
     * @brief Changes one object at a time through the operations of a code generator.
     *
     * @tparam Operations Gives `fence` and the operations on an object that a pointer into its
     *         memory names: `load`, `store`, `exchange`, `compare_exchange`, `bit_and`, `bit_or`
     *         and `bit_xor` on unsigned integers of 4 and 8 bytes, `add` on every number, and
     *         `min` and `max` on integers.
     */
    template <typename Operations>
    struct SpacedAtomics
    {
            /// @brief Orders the accesses around the call for @p visibility.
            static void fence(MemoryOrder order, MemoryScope visibility) noexcept
            {
                if (order != MemoryOrder::Relaxed)
                {
                    Operations::fence(order, visibility);
                }
            }

            /// @brief Returns the value of the object.
            template <typename Value>
            [[nodiscard]] static Value atomic_load(const Value* address, AtomicAccess how) noexcept
            {
                using Bits = BitsOf<Value>;
                const Bits bits =
                    in_space(reinterpret_cast<Bits*>(const_cast<Value*>(address)), how.space,
                             [how](auto* object) -> Bits
                             {
                                 return Operations::load(object, how);
                             });
                return __builtin_bit_cast(Value, bits);
            }

            /// @brief Gives the object the value @p value.
            template <typename Value>
            static void atomic_store(Value* address, Value value, AtomicAccess how) noexcept
            {
                using Bits = BitsOf<Value>;
                const Bits bits = __builtin_bit_cast(Bits, value);
                in_space(reinterpret_cast<Bits*>(address), how.space,
                         [how, bits](auto* object)
                         {
                             Operations::store(object, bits, how);
                         });
            }

            /// @brief Gives the object the value @p value and returns the one it had.
            template <typename Value>
            static Value atomic_exchange(Value* address, Value value, AtomicAccess how) noexcept
            {
                using Bits = BitsOf<Value>;
                const Bits bits = __builtin_bit_cast(Bits, value);
                const Bits before = in_space(reinterpret_cast<Bits*>(address), how.space,
                                             [how, bits](auto* object) -> Bits
                                             {
                                                 return Operations::exchange(object, bits, how);
                                             });
                return __builtin_bit_cast(Value, before);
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
                using Bits = BitsOf<Value>;
                const Bits wanted = __builtin_bit_cast(Bits, expected);
                const Bits bits = __builtin_bit_cast(Bits, desired);
                const Bits before = in_space(reinterpret_cast<Bits*>(address), how.space,
                                             [how, failure, wanted, bits](auto* object) -> Bits
                                             {
                                                 return Operations::compare_exchange(
                                                     object, wanted, bits, how, failure);
                                             });
                if (before == wanted)
                {
                    return true;
                }
                expected = __builtin_bit_cast(Value, before);
                return false;
            }

            /// @brief Adds @p addend to a number or moves a pointer by @p addend bytes.
            /// @return The value the object had, here and below.
            template <typename Value, typename Addend>
            static Value atomic_add(Value* address, Addend addend, AtomicAccess how) noexcept
            {
                using Number = std::conditional_t<std::is_pointer_v<Value>, BitsOf<Value>, Value>;
                const Number other = static_cast<Number>(addend);
                const Number before = in_space(reinterpret_cast<Number*>(address), how.space,
                                               [how, other](auto* object) -> Number
                                               {
                                                   return Operations::add(object, other, how);
                                               });
                return __builtin_bit_cast(Value, before);
            }

            /// @brief Gives the object @p other when that is smaller.
            template <typename Value>
            static Value atomic_min(Value* address, Value other, AtomicAccess how) noexcept
            {
                if constexpr (std::is_integral_v<Value>)
                {
                    return in_space(address, how.space,
                                    [how, other](auto* object) -> Value
                                    {
                                        return Operations::min(object, other, how);
                                    });
                }
                else
                {
                    return replace(address, how,
                                   [other](Value value)
                                   {
                                       return other < value ? other : value;
                                   });
                }
            }

            /// @brief Gives the object @p other when that is larger.
            template <typename Value>
            static Value atomic_max(Value* address, Value other, AtomicAccess how) noexcept
            {
                if constexpr (std::is_integral_v<Value>)
                {
                    return in_space(address, how.space,
                                    [how, other](auto* object) -> Value
                                    {
                                        return Operations::max(object, other, how);
                                    });
                }
                else
                {
                    return replace(address, how,
                                   [other](Value value)
                                   {
                                       return value < other ? other : value;
                                   });
                }
            }

            /// @brief Keeps the bits @p other has too.
            template <typename Value>
            static Value atomic_and(Value* address, Value other, AtomicAccess how) noexcept
            {
                return change_bits(address, other, how,
                                   [how](auto* object, auto bits)
                                   {
                                       return Operations::bit_and(object, bits, how);
                                   });
            }

            /// @brief Adds the bits of @p other.
            template <typename Value>
            static Value atomic_or(Value* address, Value other, AtomicAccess how) noexcept
            {
                return change_bits(address, other, how,
                                   [how](auto* object, auto bits)
                                   {
                                       return Operations::bit_or(object, bits, how);
                                   });
            }

            /// @brief Turns over the bits of @p other.
            template <typename Value>
            static Value atomic_xor(Value* address, Value other, AtomicAccess how) noexcept
            {
                return change_bits(address, other, how,
                                   [how](auto* object, auto bits)
                                   {
                                       return Operations::bit_xor(object, bits, how);
                                   });
            }

        private:
            /// @brief Is the unsigned integer that has the size of a @p Value.
            template <typename Value>
            using BitsOf = std::conditional_t<sizeof(Value) == sizeof(std::uint32_t), std::uint32_t,
                                              std::uint64_t>;

            /// @brief Calls @p use with @p address as a pointer into the memory @p space, so that
            /// the device need not look which one it is.
            template <typename Value, typename Use>
            static auto in_space(Value* address, MemorySpace space, Use use) noexcept
            {
                static_assert(sizeof(Value) == 4 || sizeof(Value) == 8,
                              "An atomic object has 4 or 8 bytes.");
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wsycl-strict"
                switch (space)
                {
                    case MemorySpace::Global:
                        return use((__attribute__((opencl_global)) Value*)address);
                    case MemorySpace::Local:
                        return use((__attribute__((opencl_local)) Value*)address);
                    case MemorySpace::Private:
                    case MemorySpace::Generic: break;
                }
#pragma clang diagnostic pop
                return use(address);
            }

            /// @brief Combines the bits of an integer with @p other through @p change.
            template <typename Value, typename Change>
            static Value change_bits(Value* address, Value other, AtomicAccess how,
                                     Change change) noexcept
            {
                static_assert(std::is_integral_v<Value>, "Bits are combined in integers.");
                using Bits = BitsOf<Value>;
                const Bits bits = static_cast<Bits>(other);
                return static_cast<Value>(in_space(reinterpret_cast<Bits*>(address), how.space,
                                                   [change, bits](auto* object) -> Bits
                                                   {
                                                       return change(object, bits);
                                                   }));
            }

            /// @brief Gives the object what @p next returns for its value, as one step.
            template <typename Value, typename Next>
            static Value replace(Value* address, AtomicAccess how, Next next) noexcept
            {
                Value value = atomic_load(address, {MemoryOrder::Relaxed, how.scope, how.space});
                while (!atomic_compare_exchange(address, value, next(value), how,
                                                MemoryOrder::Relaxed))
                {
                    // The failed exchange has read the new value.
                }
                return value;
            }
    };
} // namespace SushiSYCL::GpuBuiltins
