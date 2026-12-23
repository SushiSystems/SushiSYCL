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
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/launch/launch.hpp>
#include <SushiSYCL/memory_commands/fill.hpp>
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

            /// @brief Launches a kernel; `SushiSYCL::launch` calls it.
            [[nodiscard]] Status launch(const LaunchRequest& request) noexcept
            {
                return note(issue_launch(*queue_.get(), request, dependencies_, ticket_));
            }

            /// @brief Writes an element over and over; `SushiSYCL::fill` calls it.
            [[nodiscard]] Status set(void* destination, SetElement element,
                                     std::size_t count) noexcept
            {
                return count == 0 ? Status::Ok
                                  : note(issue_set(*queue_.get(), destination, element, count,
                                                   dependencies_, ticket_));
            }

            /// @brief Returns how the device wants a range to be cut into groups.
            [[nodiscard]] RangeDivision range_division() const noexcept
            {
                return range_division_of(*queue_.get());
            }

            /// @brief Runs @p kernel over @p shape, with the options of a launch.
            /// @throws sycl::exception with `errc::kernel_not_supported` for a kernel that was not
            /// compiled for the device, and with `errc::nd_range` for work-groups that do not fit.
            template <typename Name, typename Shape, typename Kernel, typename... Options>
            void run_kernel(const Shape& shape, const Kernel& kernel, const Options&... options)
            {
                const Status status = SushiSYCL::launch<Name>(*this, shape, kernel, options...);
                if (status == Status::Unsupported)
                {
                    throw sycl::exception(
                        sycl::make_error_code(sycl::errc::kernel_not_supported),
                        "the kernel was not compiled for the device of the queue");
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
                                            ticket_)),
                            "a copy");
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
                                             dependencies_, ticket_)),
                        "a host task");
            }

            /// @brief Returns the event of the command, or of an empty one when it had no work.
            [[nodiscard]] sycl::event finish()
            {
                if (!has_command_)
                {
                    require(note(issue_nothing(*queue_.get(), dependencies_, ticket_)),
                            "a command without work");
                }
                return EventAccess::make(queue_, ticket_);
            }

        private:
            /// @brief Notes that the queue has the command when @p status says so.
            Status note(Status status) noexcept
            {
                has_command_ = has_command_ || status == Status::Ok;
                return status;
            }

            const QueueShare& queue_;
            Dependencies dependencies_;
            EventTicket ticket_;
            bool has_command_ = false;
    };
} // namespace SushiSYCL::Api
