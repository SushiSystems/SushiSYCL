/**************************************************************************/
/* event.hpp                                                              */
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
 * @file event.hpp
 * @brief Declares the name of a command.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/event_tickets/command_period.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/events/command_times_access.hpp>
#include <SushiSYCL/events/ended_event_number.hpp>
#include <SushiSYCL/events/profiling_queries.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/events/shared_queue_access.hpp>
#include <SushiSYCL/events/times_share.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    struct EventAccess;

    /// @brief Marks a question to an event: a type with `return_type` and `read(event)`.
    struct EventQuestion
    {
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Names a command of a queue; copies name the same one.
        class event
        {
            public:
                /// @brief Names a command that has ended; only copies of the event name the same one.
                event() noexcept : ticket_{SushiSYCL::Api::take_ended_event_number(), 0, 0}
                {
                }

                /// @brief Returns the backend of the queue, or of the default device without one.
                [[nodiscard]] backend get_backend() const
                {
                    return queue_.get() == nullptr
                               ? device().get_backend()
                               : static_cast<backend>(
                                     SushiSYCL::Api::backend_of_queue(*queue_.get()));
                }

                /// @brief Blocks the calling thread until the command has ended.
                void wait()
                {
                    if (queue_.get() != nullptr)
                    {
                        SushiSYCL::Api::require(
                            SushiSYCL::Api::wait_for_event(*queue_.get(), ticket_),
                            "the wait for an event");
                    }
                }

                /// @brief Blocks the calling thread until every command of @p events has ended.
                static void wait(const std::vector<event>& events)
                {
                    for (event waited : events)
                    {
                        waited.wait();
                    }
                }

                /// @brief Waits as `wait` does, then hands the failures of the queue to its handler.
                void wait_and_throw()
                {
                    wait();
                    if (queue_.get() != nullptr)
                    {
                        SushiSYCL::Api::report_failures(*queue_.get());
                    }
                }

                /// @brief Waits for @p events, then hands the failures of their queues to the
                /// handlers.
                static void wait_and_throw(const std::vector<event>& events)
                {
                    wait(events);
                    for (event waited : events)
                    {
                        waited.wait_and_throw();
                    }
                }

                /// @brief Answers @p Param.
                template <typename Param>
                [[nodiscard]] typename Param::return_type get_info() const
                {
                    static_assert(std::is_base_of_v<SushiSYCL::Api::EventQuestion, Param>,
                                  "An event answers the descriptors of info::event.");
                    return Param::read(*this);
                }

                /**
                 * @brief Answers @p Param, once the command has ended.
                 *
                 * @throws sycl::exception with `errc::invalid` when the queue was made without
                 *         `property::queue::enable_profiling`, and with `errc::profiling` for a host
                 *         task that never ran.
                 */
                template <typename Param>
                [[nodiscard]] typename Param::return_type get_profiling_info() const
                {
                    static_assert(std::is_base_of_v<SushiSYCL::Api::ProfilingQuestion, Param>,
                                  "Times answer the descriptors of info::event_profiling.");
                    return Param::read(period());
                }

                friend bool operator==(const event& left, const event& right) noexcept
                {
                    return left.queue_.get() == right.queue_.get() &&
                           left.ticket_.submission == right.ticket_.submission;
                }

                friend bool operator!=(const event& left, const event& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend struct SushiSYCL::Api::EventAccess;
                friend struct std::hash<event>;

                /// @brief Names the command @p ticket of @p queue, which ran at @p times.
                event(SushiSYCL::Api::QueueShare queue, const SushiSYCL::Api::EventTicket& ticket,
                      SushiSYCL::Api::TimesShare times) noexcept
                    : queue_(std::move(queue)), ticket_(ticket), times_(std::move(times))
                {
                }

                /// @brief Returns when the command ran, once it has ended.
                [[nodiscard]] SushiSYCL::Api::CommandPeriod period() const
                {
                    if (times_.get() == nullptr)
                    {
                        throw exception(make_error_code(errc::invalid),
                                        "the event has no times; make its queue with "
                                        "property::queue::enable_profiling");
                    }
                    SushiSYCL::Api::require(SushiSYCL::Api::wait_for_event(*queue_.get(), ticket_),
                                            "the wait for the times of a command");
                    SushiSYCL::Api::CommandPeriod read;
                    const SushiSYCL::Status status =
                        SushiSYCL::Api::read_times(*times_.get(), read);
                    if (status == SushiSYCL::Status::Unsupported)
                    {
                        throw exception(make_error_code(errc::profiling),
                                        "the command has no times, as it never ran");
                    }
                    SushiSYCL::Api::require(status, "the times of a command");
                    return read;
                }

                SushiSYCL::Api::QueueShare queue_;
                SushiSYCL::Api::EventTicket ticket_;
                SushiSYCL::Api::TimesShare times_;
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Joins `sycl::event` with the commands of the library.
    struct EventAccess
    {
            /// @brief Returns the event of the command @p ticket of @p queue, with its times if the
            /// queue is timed.
            [[nodiscard]] static sycl::event make(const QueueShare& queue,
                                                  const EventTicket& ticket,
                                                  const TimesShare& times) noexcept
            {
                return {queue, ticket, times};
            }

            /// @brief Returns the name the library has for @p event, valid while the event lives.
            [[nodiscard]] static EventReference reference_of(const sycl::event& event) noexcept
            {
                return {event.queue_.get(), event.ticket_};
            }
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info
        {
            /// @brief Says how far a command has come.
            enum class event_command_status : unsigned int
            {
                submitted, /**< The device has it. */
                running,   /**< It runs; no backend tells it from a submitted one yet. */
                complete,  /**< It has ended. */
            };

            namespace event
            {
                /// @brief Asks how far the command has come.
                struct command_execution_status : SushiSYCL::Api::EventQuestion
                {
                        using return_type = event_command_status;

                        /// @brief Returns the answer of @p asked.
                        static return_type read(const sycl::event& asked)
                        {
                            const SushiSYCL::Api::EventReference reference =
                                SushiSYCL::Api::EventAccess::reference_of(asked);
                            bool has_ended = true;
                            if (reference.queue != nullptr)
                            {
                                SushiSYCL::Api::require(
                                    SushiSYCL::Api::has_event_ended(*reference.queue,
                                                                    reference.ticket, has_ended),
                                    "a query of an event");
                            }
                            return has_ended ? event_command_status::complete
                                             : event_command_status::submitted;
                        }
                };
            } // namespace event
        } // namespace info
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes an event; equal ones have equal hashes.
template <>
struct std::hash<sycl::event>
{
        std::size_t operator()(const sycl::event& event) const noexcept
        {
            return std::hash<const void*>()(event.queue_.get()) ^
                   std::hash<std::uint64_t>()(event.ticket_.submission);
        }
};
