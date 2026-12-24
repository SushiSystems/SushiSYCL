/**************************************************************************/
/* command_lane.hpp                                                       */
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
 * @file command_lane.hpp
 * @brief Declares the queue of a host stream's commands and the running of them in order.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <mutex>
#include <vector>

#include <SushiSYCL/worker_pool/worker_pool.hpp>

#include "host_commands.hpp"
#include "host_workers.hpp"
#include "stream_progress.hpp"

namespace SushiSYCL::HostBackend
{
    /**
     * @brief Keeps commands and runs them one after the other on the workers of a context.
     *
     * At most one worker runs the lane at a time, and none is held while the lane is empty or waits
     * for another one. A worker that runs it shares its ownership, so it outlives its last command.
     */
    class CommandLane final : public std::enable_shared_from_this<CommandLane>
    {
        public:
            /// @brief Creates an empty lane over @p workers, which outlive it.
            explicit CommandLane(HostWorkers& workers);

            /// @brief Returns the count of ended commands.
            [[nodiscard]] const std::shared_ptr<StreamProgress>& progress() const noexcept;

            /// @brief Returns how many commands the lane was given.
            [[nodiscard]] std::uint64_t given() const;

            /// @brief Adds @p command behind the others.
            /// @throws std::bad_alloc There is no memory for it; the lane is as it was.
            void add(HostCommand command);

            /**
             * @brief Adds a kernel over a range and copies its kernel object.
             *
             * @param size The size of the kernel object in bytes.
             * @param alignment Its alignment, a power of two.
             * @throws std::bad_alloc There is no memory for it; the lane is as it was.
             */
            void add_kernel(RangeCommand command, std::size_t size, std::size_t alignment);

            /// @brief Adds a kernel with work-groups as the function above does one over a range.
            void add_kernel(GroupCommand command, std::size_t size, std::size_t alignment);

            /// @brief Adds a kernel whose groups run at once as the first function does.
            void add_kernel(ResidentGroupCommand command, std::size_t size, std::size_t alignment);

        private:
            /// @brief Holds commands and the kernel objects they point to.
            class Batch final
            {
                public:
                    /// @brief Returns a copy of the object of @p size bytes at @p object, which
                    /// lives until `clear`.
                    [[nodiscard]] const void* keep(const void* object, std::size_t size,
                                                   std::size_t alignment);

                    /// @brief Forgets the commands and the copies and keeps the memory.
                    void clear() noexcept;

                    std::vector<HostCommand> commands; /**< Lists the commands in order. */

                private:
                    /// @brief Counts the bytes of kernel objects that need no further allocation.
                    static constexpr std::size_t K_INLINE_BYTES = 4096;

                    std::array<std::byte, K_INLINE_BYTES> first_block_;
                    std::pmr::monotonic_buffer_resource objects_{first_block_.data(),
                                                                 first_block_.size()};
            };

            /// @brief Adds @p command with a copy of its kernel object of @p size bytes.
            template <typename Command>
            void add_with_object(Command command, std::size_t size, std::size_t alignment);

            /// @brief Has a worker run the lane unless one does.
            /// @pre The caller holds the lane's lock.
            void start();

            /// @brief Queues one run of the lane on the pool.
            void post();

            /// @brief Runs commands on @p thread until none is left or one has to wait for another
            /// lane.
            void run(WorkerPool::Worker& thread) noexcept;

            /// @brief Runs the commands of the running batch that are left.
            /// @return False when one waits and will have the lane run again.
            [[nodiscard]] bool run_batch(HostWorker& worker);

            /// @brief Runs a command that never waits.
            /// @return True.
            template <typename Command>
            [[nodiscard]] bool run_one(const Command& command, HostWorker& worker);

            /// @brief Reaches a point of this lane.
            /// @return True.
            [[nodiscard]] bool run_one(const RecordCommand& command, HostWorker& worker);

            /// @brief Waits for a point of another lane.
            /// @return False when that lane will have this one run again.
            [[nodiscard]] bool run_one(const WaitCommand& command, HostWorker& worker);

            /// @brief Ends the running batch and takes the commands given meanwhile.
            /// @return False when there are none.
            [[nodiscard]] bool take_next_batch();

            HostWorkers& workers_;
            std::shared_ptr<StreamProgress> progress_;

            mutable std::mutex mutex_;
            std::array<Batch, 2> batches_;
            std::size_t given_batch_ = 0;
            std::uint64_t given_ = 0;
            bool is_running_ = false;

            // Only the worker that runs the lane touches what follows.
            std::size_t next_command_ = 0;
            std::uint64_t batch_end_ = 0;
    };
} // namespace SushiSYCL::HostBackend
