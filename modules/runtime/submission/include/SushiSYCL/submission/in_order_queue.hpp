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
#include <functional>
#include <memory>
#include <new>
#include <utility>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/command.hpp>
#include <SushiSYCL/submission/failure_cell.hpp>
#include <SushiSYCL/submission/held_commands.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Runtime
{
    class MarkPool;
    class MarkRecord;
    class StreamMarkRecord;

    /**
     * @brief Gives commands to one stream in the order it gets them, before each call returns or,
     *        behind a point the host has yet to reach, once it is reached.
     *
     * Commands are numbered from 1, and a wait for a point counts as one. After a failed command the
     * queue skips the ones that follow, except those that must run, until the failure is taken. One
     * thread at a time calls it; `completed` is for any thread.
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
            /// @pre No command waits for a point the calling thread owes.
            ~InOrderQueue();

            /**
             * @brief Gives @p command to the stream, behind the held ones.
             *
             * What it points to is in use until the queue has reached its end; the command itself is
             * done with when the call returns.
             * @return The command's failure, or the earlier one that made the queue skip it. The
             *         failure of a held command shows later.
             */
            template <HoldableCommand Issued>
            Status issue(const Issued& command)
            {
                ++issued_;
                if (is_held() && !is_skipped<Issued>(*run_))
                {
                    try
                    {
                        if (held_->join(
                                {{},
                                 [this, kept = command.held(), run = run_, sequence = issued_]
                                 {
                                     static_cast<void>(give(kept, *run, sequence));
                                 },
                                 {}}))
                        {
                            return Status::Ok;
                        }
                    }
                    catch (const std::bad_alloc&)
                    {
                        run_->fail(Status::OutOfHostMemory, issued_);
                        return Status::OutOfHostMemory;
                    }
                }
                return give(command, *run_, issued_);
            }

            /**
             * @brief Gives @p command to the stream now, ahead of the held ones.
             *
             * It is for a command the later ones build on and the held ones know nothing of, such as
             * an allocation.
             *
             * @return As `issue` does.
             */
            template <Command Issued>
            Status issue_now(const Issued& command)
            {
                ++issued_;
                const auto give_it = [this, &command]
                {
                    return give(command, *run_, issued_);
                };
                return is_held() ? held_->give_alone(give_it) : give_it();
            }

            /// @brief Marks the point behind every command issued so far.
            /// @return Without a mark, the failure of the backend; the queue goes on as it was.
            [[nodiscard]] Result<Mark> mark();

            /**
             * @brief Holds the commands that follow until the point of @p mark is reached.
             *
             * They go to the stream at once, or when the mark is issued. The calling thread waits
             * itself when the stream cannot, as for a mark of another backend. A failure from before
             * the mark becomes a failure of this queue.
             */
            void after(const Mark& mark);

            /// @brief Returns whether commands wait for a point before they go to the stream.
            [[nodiscard]] bool is_held() const noexcept
            {
                return held_->is_held();
            }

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

            /**
             * @brief Returns the failure `settle` finds and lets the queue take commands again.
             *
             * It waits for nothing. A failure that broke the device stays: every later call returns
             * it.
             */
            Status take_failure();

            /// @brief Blocks the calling thread until every command issued so far has ended.
            /// @return `Status::SelfWait` at once when a command waits for a point the thread owes.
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

            /// @brief Returns whether the failure of @p run keeps an @p Issued from running.
            template <Command Issued>
            [[nodiscard]] static bool is_skipped(const FailureCell& run) noexcept
            {
                return !Issued::K_RUNS_AFTER_FAILURE && run.status() != Status::Ok;
            }

            /// @brief Gives the command numbered @p sequence to the stream, unless @p run has failed.
            template <Command Issued>
            Status give(const Issued& command, FailureCell& run, std::uint64_t sequence)
            {
                if (is_skipped<Issued>(run))
                {
                    return run.status();
                }
                const Status given = command.run(*stream_);
                if (given != Status::Ok)
                {
                    run.fail(given, sequence);
                }
                return given;
            }

            /// @brief Marks the point of @p record, whose turn has come among the held commands.
            void record_held(StreamMarkRecord& record);

            /// @brief Puts the stream behind @p mark, which is issued, as the command @p sequence.
            void put_behind(const Mark& mark, FailureCell& run, std::uint64_t sequence);

            /// @brief Lists the queue of @p point among those whose failures this one takes over.
            void remember(const MarkRecord& point);

            /// @brief Takes over what the queue of @p upstream has failed with before its point.
            /// @return Whether it has failed.
            bool take_over(const Upstream& upstream) noexcept;

            /// @brief Starts a run after one that ended with @p failure.
            void start_run(Status failure);

            std::shared_ptr<MarkPool> marks_;
            std::unique_ptr<Stream> stream_;
            std::shared_ptr<HeldCommands> held_;
            std::uint64_t issued_ = 0;
            std::shared_ptr<FailureCell> run_;
            std::vector<Upstream> upstream_;
    };
} // namespace SushiSYCL::Runtime
