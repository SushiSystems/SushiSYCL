/**************************************************************************/
/* shared_queue.hpp                                                       */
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
 * @file shared_queue.hpp
 * @brief Declares the queue behind `sycl::queue` and its events.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <type_traits>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/group_limits.hpp>
#include <SushiSYCL/commands/range_division.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/shared_queue/queue_lane.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/command.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/mark.hpp>
#include <SushiSYCL/usm/queue_scratch.hpp>

namespace SushiSYCL::Api
{
    class RetiredQueues;

    /// @brief Says which device a queue gives its commands to.
    struct QueueDevice
    {
            Runtime::Context* context = nullptr; /**< Opens streams of the device. */
            Runtime::UsmHeap* heap = nullptr;    /**< Allocates memory of the device. */
            std::uint32_t backend = 0;           /**< Holds the backend's number. */
            std::size_t position = 0;            /**< Numbers the device in the runtime's list. */
            Runtime::GroupLimits groups;         /**< Says how large its work-groups may be. */
            RangeDivision division;              /**< Says how it wants a range to be cut. */
    };

    /// @brief Says in which order a queue runs its commands.
    enum class QueueOrder : std::uint8_t
    {
        InOrder,    /**< One after the other. */
        OutOfOrder, /**< As their dependencies allow. */
    };

    /**
     * @brief Shares one or more in-order lanes between the threads and events of a program.
     *
     * Any thread may call it. The one who creates it holds the first share; the last one to give
     * its share back hands the queue to the retired ones, which let its commands finish.
     */
    class SharedQueue final
    {
        public:
            /// @brief Counts the lanes of an out-of-order queue.
            static constexpr std::size_t K_LANES = 4;

            /**
             * @brief Creates a queue with no commands.
             *
             * @param device The device, whose context and heap outlive the queue.
             * @param callbacks Belong to the queue once it has been created.
             * @param retired Takes the queue over at its end and outlives it.
             */
            [[nodiscard]] static Result<SharedQueue*> create(const QueueDevice& device,
                                                             QueueOrder order,
                                                             const QueueCallbacks& callbacks,
                                                             RetiredQueues& retired);

            SharedQueue(const SharedQueue&) = delete;
            SharedQueue& operator=(const SharedQueue&) = delete;
            SharedQueue(SharedQueue&&) = delete;
            SharedQueue& operator=(SharedQueue&&) = delete;

            /// @brief Waits for the commands, logs the failures nobody asked for and destroys what
            /// the program hung on the queue.
            ~SharedQueue();

            /// @brief Takes a share.
            void retain() noexcept;

            /// @brief Gives a share back.
            void release() noexcept;

            /// @brief Returns the device of the queue.
            [[nodiscard]] const QueueDevice& device() const noexcept;

            /// @brief Returns what the program hung on the queue.
            [[nodiscard]] const QueueCallbacks& callbacks() const noexcept;

            /**
             * @brief Gives @p command to the device, behind @p dependencies.
             *
             * A command behind a failed one is skipped, and `take_failures` tells of that failure.
             *
             * @param ticket Gets the name of the command.
             * @return The failure of this very command.
             */
            template <Runtime::Command Issued>
            [[nodiscard]] Status issue(const Issued& command, const Dependencies& dependencies,
                                       EventTicket& ticket)
            {
                return issue_through(
                    [&command](Runtime::InOrderQueue& queue, Runtime::QueueScratch& /*scratch*/)
                    {
                        return queue.issue(command);
                    },
                    dependencies, ticket);
            }

            /**
             * @brief Lets @p give issue a command, as `issue` does.
             *
             * @param give Gets a lane's queue and the memory the kernels of that lane share, and
             *        returns the failure of the command.
             */
            template <typename Give>
            requires std::is_invocable_r_v<Status, const Give&, Runtime::InOrderQueue&,
                                           Runtime::QueueScratch&> [[nodiscard]] Status
            issue_through(const Give& give, const Dependencies& dependencies, EventTicket& ticket)
            {
                const std::vector<Runtime::Mark> foreign = marks_of_others(dependencies);
                const std::scoped_lock lock(mutex_);
                const std::uint32_t position = lane_behind(dependencies, foreign);
                Runtime::InOrderQueue& queue = lanes_[position].queue();
                const bool is_skipped = queue.status() != Status::Ok;
                const Status given = give(queue, scratches_[position]);
                ticket = {++submissions_, queue.issued(), position};
                if (is_skipped || given == Status::Ok)
                {
                    return Status::Ok;
                }
                static_cast<void>(queue.finish());
                return given;
            }

            /// @brief Blocks the calling thread until the command @p ticket names has ended.
            void wait(const EventTicket& ticket);

            /// @brief Blocks the calling thread until every command given so far has ended.
            void wait_for_all();

            /// @brief Returns whether the command @p ticket names has ended.
            [[nodiscard]] Result<bool> has_ended(const EventTicket& ticket);

            /// @brief Returns whether every command given so far has ended; those of a device that
            /// answers no longer have.
            [[nodiscard]] bool has_drained();

            /// @brief Moves up to @p capacity failures known by now to @p failures.
            /// @return How many there were room for.
            [[nodiscard]] std::size_t take_failures(Status* failures, std::size_t capacity);

        private:
            SharedQueue(const QueueDevice& device, const QueueCallbacks& callbacks,
                        RetiredQueues& retired, std::vector<QueueLane> lanes);

            /// @brief Returns marks behind the commands of @p dependencies in other queues; it takes
            /// their locks one at a time and must hold none.
            [[nodiscard]] std::vector<Runtime::Mark>
            marks_of_others(const Dependencies& dependencies);

            /// @brief Returns the lane for a command behind @p dependencies, put behind @p foreign
            /// and behind the commands of its own other lanes.
            [[nodiscard]] std::uint32_t lane_behind(const Dependencies& dependencies,
                                                    const std::vector<Runtime::Mark>& foreign);

            /// @brief Returns a mark behind the command @p ticket names, as the lane does.
            [[nodiscard]] std::optional<Runtime::Mark> mark_behind(const EventTicket& ticket);

            /// @brief Returns marks behind every command of the lanes that still have one.
            [[nodiscard]] std::vector<Runtime::Mark> marks_of_all();

            /// @brief Adds the failure of @p lane to the list, if it has shown one.
            void gather(QueueLane& lane);

            QueueDevice device_;
            QueueCallbacks callbacks_;
            RetiredQueues& retired_;
            std::atomic<std::uint32_t> shares_{1};
            std::mutex mutex_;
            std::vector<QueueLane> lanes_;
            // It frees through the lanes, so it ends before them.
            std::vector<Runtime::QueueScratch> scratches_;
            std::vector<Status> failures_;
            std::uint64_t submissions_ = 0;
            std::uint32_t next_lane_ = 0;
    };
} // namespace SushiSYCL::Api
