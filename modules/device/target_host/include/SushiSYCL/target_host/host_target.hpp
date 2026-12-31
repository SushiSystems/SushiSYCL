/**************************************************************************/
/* host_target.hpp                                                        */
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
 * @file host_target.hpp
 * @brief Declares what the host device supplies to the code of a kernel.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_host/group_context.hpp>
#include <SushiSYCL/target_host/host_architecture.hpp>
#include <SushiSYCL/target_host/host_atomics.hpp>
#include <SushiSYCL/target_host/host_half.hpp>
#include <SushiSYCL/target_host/host_math.hpp>
#include <SushiSYCL/target_host/native_order.hpp>

namespace SushiSYCL::TargetHost
{
    /**
     * @brief Serves the work-items of the group the calling thread runs.
     *
     * The members beside `fence`, the math and the atomic operations are for kernels with
     * work-groups. Every work-item of the scope makes the same calls in the same order.
     */
    struct HostTarget : HostAtomics, HostHalf, HostMath
    {
            /// @brief Counts the work-items of a group that serves a plain range: one takes a whole
            /// part of the range in a loop and never waits.
            static constexpr std::uint32_t K_RANGE_GROUP_SIZE = 1;

            /// @brief Is the instruction set of this pass.
            static constexpr std::uint64_t K_ARCHITECTURE = K_HOST_ARCHITECTURE;

            /// @brief Returns the number of the sub-group in its work-group.
            [[nodiscard]] static std::uint32_t sub_group_id() noexcept
            {
                return static_cast<std::uint32_t>(running_group->current / K_SUB_GROUP_SIZE);
            }

            /// @brief Returns how many sub-groups the work-group has.
            [[nodiscard]] static std::uint32_t sub_group_count() noexcept
            {
                return static_cast<std::uint32_t>(
                    (running_group->item_count + K_SUB_GROUP_SIZE - 1) / K_SUB_GROUP_SIZE);
            }

            /// @brief Returns the number of the work-item in its sub-group.
            [[nodiscard]] static std::uint32_t sub_group_local_id() noexcept
            {
                return static_cast<std::uint32_t>(running_group->current % K_SUB_GROUP_SIZE);
            }

            /// @brief Returns how many work-items the sub-group holds.
            [[nodiscard]] static std::uint32_t sub_group_size() noexcept
            {
                return static_cast<std::uint32_t>(size_of(*running_group, GroupScope::SubGroup));
            }

            /// @brief Returns how many work-items a full sub-group holds.
            [[nodiscard]] static constexpr std::uint32_t sub_group_max_size() noexcept
            {
                return K_SUB_GROUP_SIZE;
            }

            /// @brief Waits until all of @p scope are here; @p visibility sees what they wrote.
            static void barrier(GroupScope scope, MemoryScope visibility)
            {
                fence(MemoryOrder::AcquireRelease, visibility);
                static_cast<void>(running_group->services->wait(scope));
            }

            /// @brief Orders the accesses around the call for @p visibility.
            static void fence(MemoryOrder order, MemoryScope visibility) noexcept
            {
                if (order == MemoryOrder::Relaxed)
                {
                    return;
                }
                // One thread runs a group, so a narrower scope only holds the compiler back.
                if (visibility == MemoryScope::Device || visibility == MemoryScope::System)
                {
                    __atomic_thread_fence(native_order(order));
                }
                else
                {
                    __atomic_signal_fence(native_order(order));
                }
            }

            /// @brief Returns the value the work-item @p source of @p scope gives, or @p value when
            /// there is none.
            template <typename Value>
            [[nodiscard]] static Value select(GroupScope scope, const Value& value,
                                              std::uint64_t source)
            {
                const Value* const slots = exchange(scope, value, KeepSlots{});
                return source < size_of(*running_group, scope) ? slots[source] : value;
            }

            /// @brief Returns the values of @p scope combined in the order of the work-items.
            template <typename Value, typename Combine>
            [[nodiscard]] static Value reduce(GroupScope scope, const Value& value, Combine combine)
            {
                const auto fold = [combine](Value* slots, std::uint64_t count)
                {
                    Value total = slots[0];
                    for (std::uint64_t item = 1; item < count; ++item)
                    {
                        total = combine(total, slots[item]);
                    }
                    store(slots[0], total);
                };
                return exchange(scope, value, fold)[0];
            }

            /// @brief Returns whether @p value is true for a work-item of @p scope.
            [[nodiscard]] static bool any(GroupScope scope, bool value)
            {
                return reduce(scope, value,
                              [](bool left, bool right)
                              {
                                  return left || right;
                              });
            }

            /// @brief Returns the values up to that of the calling work-item, combined in order.
            template <typename Value, typename Combine>
            [[nodiscard]] static Value inclusive_scan(GroupScope scope, const Value& value,
                                                      Combine combine)
            {
                const std::uint64_t self = position_in(*running_group, scope);
                const auto scan = [combine](Value* slots, std::uint64_t count)
                {
                    for (std::uint64_t item = 1; item < count; ++item)
                    {
                        const Value total = combine(slots[item - 1], slots[item]);
                        store(slots[item], total);
                    }
                };
                return exchange(scope, value, scan)[self];
            }

            /// @brief Returns @p first combined with the values before that of the calling work-item.
            template <typename Value, typename Combine>
            [[nodiscard]] static Value exclusive_scan(GroupScope scope, const Value& value,
                                                      const Value& first, Combine combine)
            {
                const std::uint64_t self = position_in(*running_group, scope);
                const auto scan = [combine, &first](Value* slots, std::uint64_t count)
                {
                    Value total = first;
                    for (std::uint64_t item = 0; item < count; ++item)
                    {
                        const Value next = combine(total, slots[item]);
                        store(slots[item], total);
                        total = next;
                    }
                };
                return exchange(scope, value, scan)[self];
            }

            /// @brief Returns the memory the launch asked for, one block per work-group.
            [[nodiscard]] static void* dynamic_local_base() noexcept
            {
                return running_group->dynamic_local;
            }

            /// @brief Returns @p Size bytes the work-group shares, new ones for every call.
            template <std::size_t Size, std::size_t Alignment>
            [[nodiscard]] static void* static_local()
            {
                GroupContext& group = *running_group;
                return group.services->static_local(group.static_calls++, Size, Alignment);
            }

            /// @brief Ends the program because the host device cannot do @p operation.
            [[noreturn]] static void refuse(const char* operation)
            {
                running_group->services->refuse(operation);
            }

        private:
            /// @brief Leaves the values of an exchange as they are.
            struct KeepSlots
            {
                    template <typename Value>
                    void operator()(Value*, std::uint64_t) const noexcept
                    {
                    }
            };

            /// @brief Returns the number of the running work-item in @p scope.
            [[nodiscard]] static std::uint64_t position_in(const GroupContext& group,
                                                           GroupScope scope) noexcept
            {
                return scope == GroupScope::WorkGroup ? group.current
                                                      : group.current % K_SUB_GROUP_SIZE;
            }

            /// @brief Returns how many work-items @p scope holds.
            [[nodiscard]] static std::uint64_t size_of(const GroupContext& group,
                                                       GroupScope scope) noexcept
            {
                if (scope == GroupScope::WorkGroup)
                {
                    return group.item_count;
                }
                const std::uint64_t left =
                    group.item_count - group.current / K_SUB_GROUP_SIZE * K_SUB_GROUP_SIZE;
                return left < K_SUB_GROUP_SIZE ? left : K_SUB_GROUP_SIZE;
            }

            /// @brief Copies the bytes of @p value to @p slot, which holds no object yet.
            template <typename Value>
            static void store(Value& slot, const Value& value) noexcept
            {
                __builtin_memcpy(static_cast<void*>(&slot), &value, sizeof(Value));
            }

            /**
             * @brief Gathers a value of every work-item of @p scope and waits for them.
             *
             * @param lead Is called once with the values and their count, before anyone reads them.
             * @return The values, which last until the next but one exchange over @p scope.
             */
            template <typename Value, typename Lead>
            [[nodiscard]] static const Value* exchange(GroupScope scope, const Value& value,
                                                       Lead lead)
            {
                GroupContext& group = *running_group;
                const std::uint64_t self = position_in(group, scope);
                const std::uint64_t count = size_of(group, scope);
                auto* const slots = static_cast<Value*>(
                    group.services->exchange_slots(scope, count * sizeof(Value)));
                store(slots[self], value);
                if (group.services->wait(scope))
                {
                    lead(slots, count);
                }
                return slots;
            }
    };
} // namespace SushiSYCL::TargetHost
