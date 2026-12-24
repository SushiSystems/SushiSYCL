/**************************************************************************/
/* work_group_runner.cpp                                                  */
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
 * @file work_group_runner.cpp
 * @brief Defines how the work-items of a group take turns on one thread.
 * @author Mustafa Garip
 * @see modules/backend/work_group_runner/README.md
 */

#include <SushiSYCL/work_group_runner/work_group_runner.hpp>

#include <algorithm>
#include <exception>
#include <new>

#include <SushiSYCL/logging/log.hpp>

#include "work_group_runner_log_category.hpp"

namespace SushiSYCL::HostBackend
{
    namespace
    {
        using TargetHost::GroupContext;
        using TargetHost::GroupServices;
        using TargetHost::K_SUB_GROUP_SIZE;

        /// @brief Counts the bytes of address space of one fiber's stack.
        constexpr std::size_t K_STACK_BYTES = std::size_t{256} * 1024;

        /// @brief Returns what @p call returns; ends the program when there is no memory for it.
        template <typename Call>
        decltype(auto) call_or_end(Call&& call) noexcept
        {
            try
            {
                return call();
            }
            catch (const std::bad_alloc&)
            {
                SY_LOG_FATAL(
                    K_WORK_GROUP_RUNNER_LOG_CATEGORY,
                    "no memory for the stacks or the local memory of a running work-group; "
                    "the program ends");
                std::terminate();
            }
        }
    } // namespace

    struct WorkGroupRunner::Services
    {
            /// @brief Returns the runner behind @p context.
            static WorkGroupRunner& runner_of(GroupContext& context) noexcept
            {
                return *static_cast<Context&>(context).runner;
            }

            /// @brief Is the `wait` of the table.
            static bool wait(GroupContext& context, GroupScope scope)
            {
                return call_or_end(
                    [&]
                    {
                        return runner_of(context).wait(scope);
                    });
            }

            /// @brief Is the `exchange_slots` of the table.
            static void* exchange_slots(GroupContext& context, GroupScope scope, std::size_t size)
            {
                return call_or_end(
                    [&]
                    {
                        return runner_of(context).exchange_slots(scope, size);
                    });
            }

            /// @brief Is the `static_local` of the table.
            static void* static_local(GroupContext& context, std::uint32_t call, std::size_t size,
                                      std::size_t alignment)
            {
                return call_or_end(
                    [&]
                    {
                        return runner_of(context).static_memory_.piece(call, size, alignment);
                    });
            }

            /// @brief Is the `refuse` of the table.
            static void refuse(GroupContext& /*context*/, const char* operation) noexcept
            {
                SY_LOG_FATAL(
                    K_WORK_GROUP_RUNNER_LOG_CATEGORY,
                    "a kernel called {}, which the host device cannot do; the program ends",
                    operation);
                std::terminate();
            }

            /// @brief Is the body of every fiber of the runner @p runner.
            static void serve(void* runner) noexcept
            {
                while (true)
                {
                    call_or_end(
                        [runner]
                        {
                            static_cast<WorkGroupRunner*>(runner)->take_turn();
                        });
                }
            }

            static constexpr GroupServices K_TABLE{&wait, &exchange_slots, &static_local, &refuse};
    };

    WorkGroupRunner::WorkGroupRunner() : fibers_(K_STACK_BYTES, &Services::serve, this)
    {
        context_.services = &Services::K_TABLE;
        context_.runner = this;
    }

    void WorkGroupRunner::run(const GroupLaunch& launch,
                              const std::array<std::uint64_t, 3>& group) noexcept
    {
        call_or_end(
            [&]
            {
                launch_ = launch;
                if (!std::ranges::equal(launch.local, context_.local_range))
                {
                    prepare(launch.local);
                }
                std::ranges::copy(group, context_.group);
                context_.started = 0;
                context_.dynamic_local = dynamic_memory_.reserve(launch.dynamic_local_size);
                static_memory_.clear();
                do
                {
                    take_turn();
                } while (!has_ended());
            });
    }

    void WorkGroupRunner::prepare(const std::array<std::uint64_t, 3>& local)
    {
        std::ranges::copy(local, context_.local_range);
        const std::uint64_t count = local[0] * local[1] * local[2];
        context_.item_count = count;
        group_barrier_ = {.size = count};
        sub_group_barriers_.assign((count + K_SUB_GROUP_SIZE - 1) / K_SUB_GROUP_SIZE,
                                   {.size = K_SUB_GROUP_SIZE});
        if (count % K_SUB_GROUP_SIZE != 0)
        {
            sub_group_barriers_.back().size = count % K_SUB_GROUP_SIZE;
        }
        suspensions_.assign(count, {});
    }

    bool WorkGroupRunner::has_ended() const noexcept
    {
        return context_.waiting == 0 && context_.started == context_.item_count;
    }

    void WorkGroupRunner::take_turn()
    {
        launch_.run(launch_.argument, context_);
        if (has_ended())
        {
            if (running_place_ != FiberSet::K_THREAD)
            {
                leave_for(FiberSet::K_THREAD);
            }
        }
        else if (context_.waiting != 0)
        {
            const std::uint64_t next = next_item();
            if (next != context_.started)
            {
                leave_for(suspensions_[next].place);
            }
        }
    }

    bool WorkGroupRunner::wait(GroupScope scope)
    {
        Barrier& barrier = barrier_of(scope);
        if (++barrier.arrived == barrier.size)
        {
            barrier.arrived = 0;
            ++barrier.passes;
            return true;
        }
        if (!has_entered_)
        {
            fibers_.enter();
            has_entered_ = true;
        }
        const std::uint64_t item = context_.current;
        const std::uint32_t static_calls = context_.static_calls;
        suspensions_[item] = {&barrier, barrier.passes, running_place_};
        ++context_.waiting;
        const std::uint64_t next = next_item();
        switch_to(next == context_.started ? take_free_place() : suspensions_[next].place);
        --context_.waiting;
        suspensions_[item].barrier = nullptr;
        context_.current = item;
        context_.static_calls = static_calls;
        return false;
    }

    void* WorkGroupRunner::exchange_slots(GroupScope scope, std::size_t size)
    {
        // The slots of the last pass may still be read, so they are left alone.
        const std::uint64_t turn = barrier_of(scope).passes % 2;
        return exchanges_[static_cast<std::size_t>(scope)][turn].reserve(size);
    }

    WorkGroupRunner::Barrier& WorkGroupRunner::barrier_of(GroupScope scope) noexcept
    {
        return scope == GroupScope::WorkGroup
                   ? group_barrier_
                   : sub_group_barriers_[context_.current / K_SUB_GROUP_SIZE];
    }

    std::uint64_t WorkGroupRunner::next_item() const
    {
        const std::uint64_t current = context_.current;
        const std::uint64_t first = current - current % K_SUB_GROUP_SIZE;
        const std::uint64_t last =
            std::min<std::uint64_t>(first + K_SUB_GROUP_SIZE, context_.item_count);
        const std::array<std::array<std::uint64_t, 2>, 4> spans{
            {{current + 1, last}, {first, current}, {last, context_.item_count}, {0, first}}};
        for (const auto& [from, to] : spans)
        {
            for (std::uint64_t item = from; item < to; ++item)
            {
                if (can_run(item))
                {
                    return item;
                }
            }
        }
        SY_LOG_FATAL(K_WORK_GROUP_RUNNER_LOG_CATEGORY,
                     "{} work-items of a group of {} wait at a barrier the others never reach; the "
                     "program ends",
                     context_.waiting, context_.item_count);
        std::terminate();
    }

    bool WorkGroupRunner::can_run(std::uint64_t item) const noexcept
    {
        const Suspension& suspension = suspensions_[item];
        return item == context_.started ||
               (suspension.barrier != nullptr && suspension.barrier->passes != suspension.passes);
    }

    std::uint32_t WorkGroupRunner::take_free_place()
    {
        if (free_places_.empty())
        {
            return fibers_.add();
        }
        const std::uint32_t place = free_places_.back();
        free_places_.pop_back();
        return place;
    }

    void WorkGroupRunner::leave_for(std::uint32_t place)
    {
        // The thread waits for the end of the group and starts no other work-item.
        if (running_place_ != FiberSet::K_THREAD)
        {
            free_places_.push_back(running_place_);
        }
        switch_to(place);
    }

    void WorkGroupRunner::switch_to(std::uint32_t place) noexcept
    {
        running_place_ = place;
        fibers_.switch_to(place);
    }
} // namespace SushiSYCL::HostBackend
