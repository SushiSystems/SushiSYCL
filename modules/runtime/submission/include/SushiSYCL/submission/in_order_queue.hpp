/**************************************************************************/
/* in_order_queue.hpp                                                     */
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
 * @file in_order_queue.hpp
 * @brief Declares the queue every command of the runtime goes through.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/command.hpp>
#include <SushiSYCL/submission/failure_cell.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Runtime
{
    class MarkPool;
    struct MarkRecord;

    /**
     * @brief Gives commands to one stream in the order it gets them, before each call returns.
     *
     * Commands are numbered from 1, and a wait for another queue counts as one. After a failed
     * command the queue skips the ones that follow, except those that must run, until `finish` hands
     * the failure over. One thread at a time calls it; `completed` is for any thread.
     */
    class InOrderQueue final
    {
        public:
            /**
             * @brief Creates an empty queue over a new stream of @p context, which outlives the
             *        queue and its marks.
             *
             * @param backend The number of the backend the context belongs to.
             * @param timing Whether the queue's marks keep the time.
             */
            [[nodiscard]] static Result<std::unique_ptr<InOrderQueue>>
            create(Context& context, std::uint32_t backend, MarkerTiming timing);

            InOrderQueue(const InOrderQueue&) = delete;
            InOrderQueue& operator=(const InOrderQueue&) = delete;
            InOrderQueue(InOrderQueue&&) = delete;
            InOrderQueue& operator=(InOrderQueue&&) = delete;

            /// @brief Waits for the commands given so far; their failure shows in the marks left.
            ~InOrderQueue();

            /**
             * @brief Gives @p command to the stream.
             *
             * What the command points to is in use until the queue has reached its end; the
             * command itself is done with when the call returns.
             *
             * @return The command's failure, or the earlier one that made the queue skip it.
             */
            template <Command Issued>
            Status issue(const Issued& command)
            {
                ++issued_;
                if constexpr (!Issued::K_RUNS_AFTER_FAILURE)
                {
                    if (const Status earlier = run_->status(); earlier != Status::Ok)
                    {
                        return earlier;
                    }
                }
                const Status given = command.run(*stream_);
                if (given != Status::Ok)
                {
                    run_->fail(given, issued_);
                }
                return given;
            }

            /// @brief Marks the point behind every command issued so far.
            /// @return Without a mark, the failure of the backend; the queue goes on as it was.
            [[nodiscard]] Result<Mark> mark();

            /**
             * @brief Holds the commands that follow until the queue of @p mark has reached it.
             *
             * The calling thread waits itself when the stream cannot, as for a mark of another
             * backend. A failure from before the mark becomes a failure of this queue.
             */
            void after(const Mark& mark);

            /// @brief Returns the failure known so far, or `Status::Ok`.
            Status status() const noexcept;

            /**
             * @brief Takes over the failures the queues it was put behind have shown by now.
             *
             * It waits for nothing, so a failure that shows later is taken by a later call.
             *
             * @return What `status` returns afterwards.
             */
            Status settle() noexcept;

            /// @brief Blocks the calling thread until every command issued so far has ended.
            Status wait_until_idle();

            /**
             * @brief Waits as `wait_until_idle` does, returns the first failure since the last call
             *        and starts afresh.
             *
             * A failure that broke the device stays: every later call returns it.
             */
            Status finish();

            /// @brief Returns the number of the last command issued.
            [[nodiscard]] std::uint64_t issued() const noexcept;

            /// @brief Returns the number of the last command known to have ended.
            [[nodiscard]] std::uint64_t completed() const noexcept;

        private:
            /// @brief Holds the point of another queue that this one was put behind.
            struct Upstream
            {
                    std::shared_ptr<FailureCell> run; /**< Holds that queue's failure. */
                    std::uint64_t sequence;           /**< Numbers its last command before. */
                    std::uint64_t wait;               /**< Numbers this queue's wait for it. */
            };

            InOrderQueue(std::unique_ptr<Stream> stream, std::shared_ptr<MarkPool> marks);

            /// @brief Lists the queue of @p point among those whose failures this one takes over.
            /// @return False when there is no memory for it.
            [[nodiscard]] bool remember(const MarkRecord& point);

            /// @brief Takes over what the queue of @p upstream has failed with before its point.
            void take_failure(const Upstream& upstream) noexcept;

            /// @brief Starts a run after one that ended with @p failure.
            void start_run(Status failure);

            std::shared_ptr<MarkPool> marks_;
            std::unique_ptr<Stream> stream_;
            std::uint64_t issued_ = 0;
            std::shared_ptr<FailureCell> run_;
            std::vector<Upstream> upstream_;
    };
} // namespace SushiSYCL::Runtime
