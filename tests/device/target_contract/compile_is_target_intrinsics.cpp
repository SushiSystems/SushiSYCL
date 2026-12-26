/**************************************************************************/
/* compile_is_target_intrinsics.cpp                                       */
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
 * @file compile_is_target_intrinsics.cpp
 * @brief Checks which types can serve as the target of a compiler pass.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/is_target_intrinsics.hpp>

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

#include "math_primitives.hpp"

namespace TargetIntrinsicsChecks
{
    using SushiSYCL::AtomicAccess;
    using SushiSYCL::GroupScope;
    using SushiSYCL::MemoryOrder;
    using SushiSYCL::MemoryScope;

    /// @brief Supplies everything but local memory.
    struct WithoutLocalMemory
    {
            static constexpr std::uint32_t K_RANGE_GROUP_SIZE = 64;

            static std::uint32_t sub_group_id();
            static std::uint32_t sub_group_count();
            static std::uint32_t sub_group_local_id();
            static std::uint32_t sub_group_size();
            static std::uint32_t sub_group_max_size();
            static void barrier(GroupScope scope, MemoryScope visibility);
            static void fence(MemoryOrder order, MemoryScope visibility);

            template <typename Value>
            static Value select(GroupScope scope, const Value& value, std::uint64_t source);

            template <typename Value, typename Combine>
            static Value reduce(GroupScope scope, const Value& value, Combine combine);

            static bool any(GroupScope scope, bool value);

            template <typename Value, typename Combine>
            static Value inclusive_scan(GroupScope scope, const Value& value, Combine combine);

            template <typename Value, typename Combine>
            static Value exclusive_scan(GroupScope scope, const Value& value, const Value& first,
                                        Combine combine);
    };

    /// @brief Supplies everything but atomic operations.
    struct WithoutAtomics : WithoutLocalMemory
    {
            static void* dynamic_local_base();

            template <std::size_t Size, std::size_t Alignment>
            static void* static_local();
    };

    /// @brief Supplies everything but math.
    struct WithoutMath : WithoutAtomics
    {
            static int atomic_load(const int* address, AtomicAccess how);
            static void atomic_store(int* address, int value, AtomicAccess how);
            static int atomic_exchange(int* address, int value, AtomicAccess how);
            static bool atomic_compare_exchange(int* address, int& expected, int desired,
                                                AtomicAccess how, MemoryOrder failure);
            static int atomic_add(int* address, int addend, AtomicAccess how);
            static int atomic_min(int* address, int other, AtomicAccess how);
            static int atomic_max(int* address, int other, AtomicAccess how);
            static int atomic_and(int* address, int other, AtomicAccess how);
            static int atomic_or(int* address, int other, AtomicAccess how);
            static int atomic_xor(int* address, int other, AtomicAccess how);
    };

    /// @brief Supplies everything but the end of a kernel that asks for too much.
    struct WithoutRefusal : WithoutMath, MathAndHalf
    {
    };

    /// @brief Supplies everything.
    struct Complete : WithoutRefusal
    {
            [[noreturn]] static void refuse(const char* operation);
    };
} // namespace TargetIntrinsicsChecks

static_assert(SushiSYCL::is_target_intrinsics_v<TargetIntrinsicsChecks::Complete>);
static_assert(!SushiSYCL::is_target_intrinsics_v<TargetIntrinsicsChecks::WithoutLocalMemory>);
static_assert(!SushiSYCL::is_target_intrinsics_v<TargetIntrinsicsChecks::WithoutAtomics>);
static_assert(!SushiSYCL::is_target_intrinsics_v<TargetIntrinsicsChecks::WithoutMath>);
static_assert(!SushiSYCL::is_target_intrinsics_v<TargetIntrinsicsChecks::WithoutRefusal>);
static_assert(!SushiSYCL::is_target_intrinsics_v<int>);
