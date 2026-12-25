/**************************************************************************/
/* work_group_runner.hpp                                                  */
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
 * @file work_group_runner.hpp
 * @brief Declares what runs the work-items of one group on the calling thread.
 * @author Mustafa Garip
 * @see modules/backend/work_group_runner/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/fiber/fiber_set.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_host/group_context.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>
#include <SushiSYCL/work_group_runner/local_memory.hpp>

namespace SushiSYCL::HostBackend
{
    /// @brief Holds what the work-groups of one launch have in common.
    struct GroupLaunch
    {
            TargetHost::GroupInvoker run;       /**< Runs work-items of a group. */
            const void* argument;               /**< Points to the kernel object. */
            std::array<std::uint64_t, 3> local; /**< Counts the work-items of a group. */
            std::size_t dynamic_local_size;     /**< Counts a group's bytes of dynamic memory. */
    };

    /**
     * @brief Runs work-groups one after the other on one thread.
     *
     * The work-items take turns: one runs until it waits or ends. A kernel that never waits needs no
     * fiber. The fibers and the local memory stay for the next group.
     */
    class WorkGroupRunner final : private TargetHost::GroupServices
    {
        public:
            /// @brief Holds no fiber and no local memory yet.
            WorkGroupRunner();

            WorkGroupRunner(const WorkGroupRunner&) = delete;
            WorkGroupRunner& operator=(const WorkGroupRunner&) = delete;
            WorkGroupRunner(WorkGroupRunner&&) = delete;
            WorkGroupRunner& operator=(WorkGroupRunner&&) = delete;
            ~WorkGroupRunner() = default;

            /**
             * @brief Runs every work-item of the group with the indices @p group.
             *
             * A kernel whose work-items cannot all pass a barrier ends the program.
             *
             * @pre No entry of the launch's local range is 0. Every call comes from one thread.
             */
            void run(const GroupLaunch& launch, const std::array<std::uint64_t, 3>& group) noexcept;

        private:
            /// @brief Counts how many of some work-items have come to a point.
            struct Barrier
            {
                    std::uint64_t size = 0;    /**< Counts those that have to come. */
                    std::uint64_t arrived = 0; /**< Counts those that wait. */
                    std::uint64_t passes = 0;  /**< Counts how often all have come. */
            };

            /// @brief Says what a work-item waits for.
            struct Suspension
            {
                    const Barrier* barrier =
                        nullptr;              /**< Is the barrier; null when it waits not. */
                    std::uint64_t passes = 0; /**< Counts the passes of the barrier before. */
                    std::uint32_t place = 0;  /**< Is the fiber the work-item stays on. */
            };

            [[nodiscard]] bool wait(GroupScope scope) noexcept override;
            [[nodiscard]] void* exchange_slots(GroupScope scope,
                                               std::size_t size) noexcept override;
            [[nodiscard]] void* static_local(std::uint32_t call, std::size_t size,
                                             std::size_t alignment) noexcept override;
            [[noreturn]] void refuse(const char* operation) noexcept override;

            /// @brief Is the body of every fiber of the runner @p runner.
            static void serve(void* runner) noexcept;

            /// @brief Sizes the barriers for groups of @p local work-items.
            void prepare(const std::array<std::uint64_t, 3>& local);

            /// @brief Returns whether every work-item of the group has ended.
            [[nodiscard]] bool has_ended() const noexcept;

            /// @brief Runs work-items on the running fiber until one ends while others wait, and
            /// hands the thread to one of those.
            void take_turn();

            /// @brief Suspends the running work-item until all of @p scope have come.
            /// @return True for the last one, which is never suspended.
            [[nodiscard]] bool pass_barrier(GroupScope scope);

            /// @brief Returns the barrier of @p scope the running work-item takes part in.
            [[nodiscard]] Barrier& barrier_of(GroupScope scope) noexcept;

            /**
             * @brief Returns the work-item to run after the current one.
             *
             * It prefers the current sub-group and leaves it only when none of its work-items can
             * run, so one pair of exchange buffers serves all sub-groups.
             */
            [[nodiscard]] std::uint64_t next_item() const;

            /// @brief Returns whether the work-item @p item may run now or has yet to start.
            [[nodiscard]] bool can_run(std::uint64_t item) const noexcept;

            /// @brief Returns a fiber on which no work-item is suspended.
            [[nodiscard]] std::uint32_t take_free_place();

            /// @brief Frees the running fiber and switches to @p place.
            void leave_for(std::uint32_t place);

            /// @brief Switches to the fiber @p place.
            void switch_to(std::uint32_t place) noexcept;

            TargetHost::GroupContext context_;
            FiberSet fibers_;
            GroupLaunch launch_{};
            Barrier group_barrier_;
            std::vector<Barrier> sub_group_barriers_;
            std::vector<Suspension> suspensions_;
            std::vector<std::uint32_t> free_places_;
            std::uint32_t running_place_ = FiberSet::K_THREAD;
            bool has_entered_ = false;
            std::array<std::array<LocalBlock, 2>, 2> exchanges_;
            StaticLocalMemory static_memory_;
            LocalBlock dynamic_memory_;
    };
} // namespace SushiSYCL::HostBackend
