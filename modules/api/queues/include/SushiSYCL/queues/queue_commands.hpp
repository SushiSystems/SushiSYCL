/**************************************************************************/
/* queue_commands.hpp                                                     */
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
 * @file queue_commands.hpp
 * @brief Declares the receiver of the commands `sycl::queue` and `sycl::handler` give.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <utility>

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/commands/range_division.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/events/shared_queue_access.hpp>
#include <SushiSYCL/events/times_share.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/kernel_bundles/register_kernel.hpp>
#include <SushiSYCL/launch/launch.hpp>
#include <SushiSYCL/memory_commands/fill.hpp>
#include <SushiSYCL/queues/byte_rows.hpp>
#include <SushiSYCL/queues/kept_host_task.hpp>
#include <SushiSYCL/queues/queue_access.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Gives a queue one command behind its dependencies and names it with an event.
    class QueueCommands final
    {
        public:
            /// @brief Gives the command to @p queue behind @p dependencies; both outlive this.
            QueueCommands(const QueueShare& queue, const Dependencies& dependencies) noexcept
                : queue_(queue), dependencies_(dependencies)
            {
            }

            /// @brief Returns what the command waits for.
            [[nodiscard]] const Dependencies& dependencies() const noexcept
            {
                return dependencies_;
            }

            /// @brief Gives the command behind @p dependencies, which outlive this, in the place of
            /// those before.
            /// @pre No command has been given.
            void start_behind(const Dependencies& dependencies) noexcept
            {
                dependencies_ = dependencies;
            }

            /// @brief Launches a kernel; `SushiSYCL::launch` calls it.
            [[nodiscard]] Status launch(const LaunchRequest& request) noexcept
            {
                return note(
                    issue_launch(*queue_.get(), request, dependencies_, ticket_, times_.receive()));
            }

            /// @brief Writes an element over and over; `SushiSYCL::fill` calls it.
            [[nodiscard]] Status set(void* destination, SetElement element,
                                     std::size_t count) noexcept
            {
                return count == 0 ? Status::Ok
                                  : note(issue_set(*queue_.get(), destination, element, count,
                                                   dependencies_, ticket_, times_.receive()));
            }

            /// @brief Returns how the device wants a range to be cut into groups.
            [[nodiscard]] RangeDivision range_division() const noexcept
            {
                return range_division_of(*queue_.get());
            }

            /// @brief Runs @p kernel of the program over @p shape, with the options of a launch, and
            /// makes it known to `sycl::get_kernel_id`.
            /// @throws sycl::exception with `errc::kernel_not_supported` for a kernel the device
            /// cannot run, and with `errc::nd_range` for work-groups that do not fit.
            template <typename Name, typename Shape, typename Kernel, typename... Options>
            void run_kernel(const Shape& shape, const Kernel& kernel, const Options&... options)
            {
                register_kernel<Name, Shape, Kernel>();
                run_unlisted<Name>(shape, kernel, options...);
            }

            /// @brief Runs a @p kernel of the library as `run_kernel` does.
            template <typename Name = void, typename Shape, typename Kernel, typename... Options>
            void run_unlisted(const Shape& shape, const Kernel& kernel, const Options&... options)
            {
                const Status status = SushiSYCL::launch<Name>(*this, shape, kernel, options...);
                if (status == Status::Unsupported)
                {
                    throw sycl::exception(
                        sycl::make_error_code(sycl::errc::kernel_not_supported),
                        "the kernel was not compiled for the device of the queue, or asks for "
                        "something the device does not have");
                }
                require(status, "a launch");
            }

            /// @brief Writes @p value to @p count elements from @p destination on.
            template <typename Value>
            void fill(Value* destination, const Value& value, std::size_t count)
            {
                require(SushiSYCL::fill(*this, destination, value, count), "a fill");
            }

            /// @brief Copies @p size bytes.
            void copy(void* destination, const void* source, std::size_t size)
            {
                if (size != 0)
                {
                    require(note(issue_copy(*queue_.get(), destination, source, size, dependencies_,
                                            ticket_, times_.receive())),
                            "a copy");
                }
            }

            /// @brief Copies the bytes of @p source_rows in their order to @p destination_rows,
            /// which have at least as many.
            void copy_rows(void* destination, const ByteRows& destination_rows, const void* source,
                           const ByteRows& source_rows)
            {
                if (source_rows.row_size * source_rows.row_count * source_rows.slice_count != 0)
                {
                    require(
                        note(issue_row_copy(*queue_.get(), destination, destination_rows, source,
                                            source_rows, dependencies_, ticket_, times_.receive())),
                        "a copy");
                }
            }

            /// @brief Holds every later command of the queue until the dependencies have ended and,
            /// as @p kind says, all commands before this one.
            void block(BarrierKind kind)
            {
                require(note(issue_barrier(*queue_.get(), kind, dependencies_, ticket_,
                                           times_.receive())),
                        "a barrier");
            }

            /// @brief Waits for a semaphore of another interface or signals it, as @p use says.
            /// @throws sycl::exception with `errc::invalid` for an out-of-order queue.
            void use_semaphore(const SemaphoreUse& use)
            {
                if (!runs_in_order(*queue_.get()))
                {
                    throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                          "a queue that uses a semaphore of another interface runs "
                                          "its commands in order");
                }
                require(note(issue_semaphore(*queue_.get(), use, dependencies_, ticket_,
                                             times_.receive())),
                        "the use of a semaphore");
            }

            /// @brief Launches @p graph, which lives until this returns.
            /// @throws sycl::exception with `errc::invalid` for a graph of another device.
            void launch_graph(SharedExecutable& graph)
            {
                require(note(issue_graph(*queue_.get(), graph, dependencies_, ticket_,
                                         times_.receive())),
                        "the launch of a graph");
            }

            /// @brief Holds @p owner until the command has ended, if there is one.
            template <typename Owner>
            void keep_until_end(Owner owner)
            {
                if (has_command_)
                {
                    SharedQueue& queue = *queue_.get();
                    const EventReference command{&queue, ticket_};
                    EventTicket released;
                    TimesShare unread;
                    const Status kept =
                        issue_host_task(queue, KeptHostTask<Keep<Owner>>::request_of({owner}, {}),
                                        {&command, 1}, released, unread.receive());
                    if (kept != Status::Ok)
                    {
                        static_cast<void>(wait_for_event(queue, ticket_));
                    }
                    require(kept, "the end of a copy");
                }
            }

            /// @brief Calls @p task on a thread of the host.
            template <typename Task>
            void run_on_host(Task task)
            {
                SharedQueue& queue = *queue_.get();
                require(note(issue_host_task(queue,
                                             KeptHostTask<Task>::request_of(
                                                 std::move(task), callbacks_of_queue(queue)),
                                             dependencies_, ticket_, times_.receive())),
                        "a host task");
            }

            /// @brief Returns the name of the command, or null as long as there is none.
            [[nodiscard]] const EventTicket* command() const noexcept
            {
                return has_command_ ? &ticket_ : nullptr;
            }

            /// @brief Returns the event of the command, or of an empty one when it had no work.
            [[nodiscard]] sycl::event finish()
            {
                if (!has_command_)
                {
                    require(note(issue_nothing(*queue_.get(), dependencies_, ticket_,
                                               times_.receive())),
                            "a command without work");
                }
                return EventAccess::make(queue_, ticket_, times_);
            }

        private:
            /// @brief Holds an object and lets go of it when it is called.
            template <typename Owner>
            struct Keep
            {
                    Owner owner; /**< Is the object. */

                    void operator()() noexcept
                    {
                        owner = {};
                    }
            };

            /// @brief Notes that the queue has the command when @p status says so.
            Status note(Status status) noexcept
            {
                has_command_ = has_command_ || status == Status::Ok;
                return status;
            }

            const QueueShare& queue_;
            Dependencies dependencies_;
            EventTicket ticket_;
            TimesShare times_;
            bool has_command_ = false;
    };
} // namespace SushiSYCL::Api
