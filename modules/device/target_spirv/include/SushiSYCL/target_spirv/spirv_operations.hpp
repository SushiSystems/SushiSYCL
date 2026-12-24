/**************************************************************************/
/* spirv_operations.hpp                                                   */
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
 * @file spirv_operations.hpp
 * @brief Declares SPIR-V's atomic instructions as the operations of a GPU's atomics.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_spirv/spirv_instructions.hpp>
#include <SushiSYCL/target_spirv/spirv_words.hpp>

namespace SushiSYCL::TargetSpirv
{
/// @brief Declares @p name, which returns what SPIR-V's @p builtin returns: the object's old value.
#define SUSHISYCL_SPIRV_OPERATION(name, builtin)                                                   \
    template <typename Object, typename Value>                                                     \
    static Value name(Object* object, Value value, AtomicAccess how) noexcept                      \
    {                                                                                              \
        return builtin(object, spirv_scope(how.scope), spirv_semantics(how.order), value);         \
    }

    /// @brief Holds the operations of `GpuBuiltins::SpacedAtomics` as SPIR-V's instructions.
    struct SpirvOperations
    {
            SUSHISYCL_SPIRV_OPERATION(bit_and, __spirv_AtomicAnd)
            SUSHISYCL_SPIRV_OPERATION(bit_or, __spirv_AtomicOr)
            SUSHISYCL_SPIRV_OPERATION(bit_xor, __spirv_AtomicXor)
            SUSHISYCL_SPIRV_OPERATION(exchange, __spirv_AtomicExchange)

            /// @brief Orders the accesses around the call for @p visibility.
            static void fence(MemoryOrder order, MemoryScope visibility) noexcept
            {
                __spirv_MemoryBarrier(spirv_scope(visibility), spirv_semantics(order));
            }

            /// @brief Returns the bits of the object.
            template <typename Object>
            [[nodiscard]] static auto load(Object* object, AtomicAccess how) noexcept
            {
                using Value = std::conditional_t<sizeof(Object) == sizeof(std::uint32_t),
                                                 std::uint32_t, std::uint64_t>;
                return __spirv_AtomicLoad<Value>(object, spirv_scope(how.scope),
                                                 spirv_semantics(how.order));
            }

            /// @brief Gives the object the bits @p value.
            template <typename Object, typename Value>
            static void store(Object* object, Value value, AtomicAccess how) noexcept
            {
                __spirv_AtomicStore(object, spirv_scope(how.scope), spirv_semantics(how.order),
                                    value);
            }

            /// @brief Gives the object the bits @p desired if it has the bits @p expected.
            /// @return The bits the object had.
            template <typename Object, typename Value>
            static Value compare_exchange(Object* object, Value expected, Value desired,
                                          AtomicAccess how, MemoryOrder failure) noexcept
            {
                return __spirv_AtomicCompareExchange(object, spirv_scope(how.scope),
                                                     spirv_semantics(how.order),
                                                     spirv_semantics(failure), desired, expected);
            }

            /// @brief Adds @p value to a number.
            template <typename Object, typename Value>
            static Value add(Object* object, Value value, AtomicAccess how) noexcept
            {
                if constexpr (std::is_floating_point_v<Value>)
                {
                    return __spirv_AtomicFAddEXT(object, spirv_scope(how.scope),
                                                 spirv_semantics(how.order), value);
                }
                else
                {
                    return __spirv_AtomicIAdd(object, spirv_scope(how.scope),
                                              spirv_semantics(how.order), value);
                }
            }

            /// @brief Gives the object @p value when that is smaller.
            template <typename Object, typename Value>
            static Value min(Object* object, Value value, AtomicAccess how) noexcept
            {
                if constexpr (std::is_signed_v<Value>)
                {
                    return __spirv_AtomicSMin(object, spirv_scope(how.scope),
                                              spirv_semantics(how.order), value);
                }
                else
                {
                    return __spirv_AtomicUMin(object, spirv_scope(how.scope),
                                              spirv_semantics(how.order), value);
                }
            }

            /// @brief Gives the object @p value when that is larger.
            template <typename Object, typename Value>
            static Value max(Object* object, Value value, AtomicAccess how) noexcept
            {
                if constexpr (std::is_signed_v<Value>)
                {
                    return __spirv_AtomicSMax(object, spirv_scope(how.scope),
                                              spirv_semantics(how.order), value);
                }
                else
                {
                    return __spirv_AtomicUMax(object, spirv_scope(how.scope),
                                              spirv_semantics(how.order), value);
                }
            }
    };

#undef SUSHISYCL_SPIRV_OPERATION
} // namespace SushiSYCL::TargetSpirv
