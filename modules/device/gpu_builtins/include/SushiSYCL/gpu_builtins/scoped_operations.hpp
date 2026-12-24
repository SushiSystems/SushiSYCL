/**************************************************************************/
/* scoped_operations.hpp                                                  */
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
 * @file scoped_operations.hpp
 * @brief Declares clang's atomic operations with a scope, for the atomics of a GPU.
 * @author Mustafa Garip
 * @see modules/device/gpu_builtins/README.md
 */

#pragma once

#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

namespace SushiSYCL::GpuBuiltins
{
    /// @brief Returns the number clang's scoped operations take for @p order.
    [[nodiscard]] constexpr int native_order(MemoryOrder order) noexcept
    {
        switch (order)
        {
            case MemoryOrder::Relaxed: return __ATOMIC_RELAXED;
            case MemoryOrder::Acquire: return __ATOMIC_ACQUIRE;
            case MemoryOrder::Release: return __ATOMIC_RELEASE;
            case MemoryOrder::AcquireRelease: return __ATOMIC_ACQ_REL;
            case MemoryOrder::Sequential: break;
        }
        return __ATOMIC_SEQ_CST;
    }

    /// @brief Returns the number clang's scoped operations take for @p scope.
    [[nodiscard]] constexpr int native_scope(MemoryScope scope) noexcept
    {
        switch (scope)
        {
            case MemoryScope::WorkItem: return __MEMORY_SCOPE_SINGLE;
            case MemoryScope::SubGroup: return __MEMORY_SCOPE_WVFRNT;
            case MemoryScope::WorkGroup: return __MEMORY_SCOPE_WRKGRP;
            case MemoryScope::Device: return __MEMORY_SCOPE_DEVICE;
            case MemoryScope::System: break;
        }
        return __MEMORY_SCOPE_SYSTEM;
    }

/// @brief Declares @p name, which returns what clang's @p builtin returns: the object's old value.
#define SUSHISYCL_SCOPED_OPERATION(name, builtin)                                                  \
    template <typename Object, typename Value>                                                     \
    static Value name(Object* object, Value value, AtomicAccess how) noexcept                      \
    {                                                                                              \
        return builtin(object, value, native_order(how.order), native_scope(how.scope));           \
    }

    /// @brief Holds the operations of `SpacedAtomics` as clang's `__scoped_atomic` built-ins.
    struct ScopedOperations
    {
            SUSHISYCL_SCOPED_OPERATION(add, __scoped_atomic_fetch_add)
            SUSHISYCL_SCOPED_OPERATION(bit_and, __scoped_atomic_fetch_and)
            SUSHISYCL_SCOPED_OPERATION(bit_or, __scoped_atomic_fetch_or)
            SUSHISYCL_SCOPED_OPERATION(bit_xor, __scoped_atomic_fetch_xor)
            SUSHISYCL_SCOPED_OPERATION(exchange, __scoped_atomic_exchange_n)
            SUSHISYCL_SCOPED_OPERATION(max, __scoped_atomic_fetch_max)
            SUSHISYCL_SCOPED_OPERATION(min, __scoped_atomic_fetch_min)

            /// @brief Orders the accesses around the call for @p visibility.
            static void fence(MemoryOrder order, MemoryScope visibility) noexcept
            {
                __scoped_atomic_thread_fence(native_order(order), native_scope(visibility));
            }

            /// @brief Returns the bits of the object.
            template <typename Object>
            [[nodiscard]] static auto load(Object* object, AtomicAccess how) noexcept
            {
                return __scoped_atomic_load_n(object, native_order(how.order),
                                              native_scope(how.scope));
            }

            /// @brief Gives the object the bits @p value.
            template <typename Object, typename Value>
            static void store(Object* object, Value value, AtomicAccess how) noexcept
            {
                __scoped_atomic_store_n(object, value, native_order(how.order),
                                        native_scope(how.scope));
            }

            /// @brief Gives the object the bits @p desired if it has the bits @p expected.
            /// @return The bits the object had.
            template <typename Object, typename Value>
            static Value compare_exchange(Object* object, Value expected, Value desired,
                                          AtomicAccess how, MemoryOrder failure) noexcept
            {
                __scoped_atomic_compare_exchange_n(object, &expected, desired, false,
                                                   native_order(how.order), native_order(failure),
                                                   native_scope(how.scope));
                return expected;
            }
    };

#undef SUSHISYCL_SCOPED_OPERATION
} // namespace SushiSYCL::GpuBuiltins
