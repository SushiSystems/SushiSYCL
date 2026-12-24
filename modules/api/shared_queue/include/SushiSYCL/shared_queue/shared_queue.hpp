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
#include <memory>
#include <mutex>
#include <optional>
#include <type_traits>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/group_limits.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/commands/range_division.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/host_tasks/host_tasks.hpp>
#include <SushiSYCL/shared_queue/drain_state.hpp>
#include <SushiSYCL/shared_queue/drainable.hpp>
#include <SushiSYCL/shared_queue/host_task_marks.hpp>
#include <SushiSYCL/shared_queue/mark_list.hpp>
#include <SushiSYCL/shared_queue/queue_lane.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/command.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/mark.hpp>
#include <SushiSYCL/usm/queue_scratch.hpp>

namespace SushiSYCL::Runtime
{
    class Device;
} // namespace SushiSYCL::Runtime

namespace SushiSYCL::Api
{
    class QueueRecorder;
    class RetiredObjects;

    /// @brief Says which device a queue gives its commands to.
    struct QueueDevice
    {
            Runtime::Context* context = nullptr; /**< Opens streams of the device. */
            Runtime::UsmHeap* heap = nullptr;    /**< Allocates memory of the device. */
            std::uint32_t backend = 0;           /**< Holds the backend's number. */
            std::size_t position = 0;            /**< Numbers the device in the runtime's list. */
            Runtime::GroupLimits groups;         /**< Says how large its work-groups may be. */
            RangeDivision division;              /**< Says how it wants a range to be cut. */
            bool shares_host_memory = false;     /**< Says whether it works in the host's memory. */
            const Runtime::Device* device = nullptr; /**< Answers queries about itself. */
    };

    /// @brief Says in which order a queue runs its commands.
    enum class QueueOrder : std::uint8_t
    {
        InOrder,    /**< One after the other. */
        OutOfOrder, /**< As their dependencies allow. */
    };

    /// @brief Says what a barrier waits for.
    enum class BarrierReach : std::uint8_t
    {
        Dependencies, /**< The commands it names. */
        Everything,   /**< Every command the queue has. */
    };

    /// @brief Says how a queue treats its commands.
    struct QueueSettings
    {
            QueueOrder order; /**< Is the order it runs them in. */
            Runtime::MarkerTiming timing =
                Runtime::MarkerTiming::Untimed; /**< Says whether its marks keep the time. */
            bool only_records = false; /**< Says whether it has a recorder as long as it lives, so
                                          that it needs no lane. */
    };

    /**
     * @brief Shares one or more in-order lanes between the threads and events of a program.
     *
     * Any thread may call it. The one who creates it holds the first share; the last one to give
     * its share back hands the queue to the retired ones, which let its commands finish.
     */
    class SharedQueue final : public Drainable
    {
        public:
            /// @brief Counts the lanes an out-of-order queue begins with.
            static constexpr std::size_t K_LANES = 4;

            /**
             * @brief Creates a queue with no commands.
             *
             * @param device The device, whose context and heap outlive the queue.
             * @param callbacks Belong to the queue once it has been created.
             * @param retired Takes the queue over at its end and outlives it.
             */
            [[nodiscard]] static Result<SharedQueue*> create(const QueueDevice& device,
                                                             QueueSettings settings,
                                                             const QueueCallbacks& callbacks,
                                                             RetiredObjects& retired);

            SharedQueue(const SharedQueue&) = delete;
            SharedQueue& operator=(const SharedQueue&) = delete;
            SharedQueue(SharedQueue&&) = delete;
            SharedQueue& operator=(SharedQueue&&) = delete;

            /// @brief Waits for the commands, logs the failures nobody asked for and destroys what
            /// the program hung on the queue.
            ~SharedQueue() override;

            /// @brief Takes a share.
            void retain() noexcept;

            /// @brief Gives a share back.
            void release() noexcept;

            /// @brief Returns the device of the queue.
            [[nodiscard]] const QueueDevice& device() const noexcept;

            /// @brief Returns what the program hung on the queue.
            [[nodiscard]] const QueueCallbacks& callbacks() const noexcept;

            /// @brief Returns whether the commands run one after the other.
            [[nodiscard]] bool is_in_order() const noexcept;

            /// @brief Returns whether the marks of the queue keep the time.
            [[nodiscard]] bool is_timed() const noexcept;

            /**
             * @brief Gives the commands that follow to @p recorder in place of the device.
             *
             * The functions below still reach the device; whoever issues a command asks for the
             * recorder first.
             * @return `Status::GraphMisuse` when the queue has another recorder.
             */
            [[nodiscard]] Status start_recording(std::shared_ptr<QueueRecorder> recorder);

            /// @brief Gives the commands that follow to the device again.
            /// @return `Status::GraphMisuse` when the queue has another recorder than @p recorder.
            Status stop_recording(const QueueRecorder& recorder);

            /// @brief Returns what gets the commands in place of the device, or null.
            [[nodiscard]] std::shared_ptr<QueueRecorder> recorder();

            /// @brief Returns what got the commands in place of the device last, or null when it is
            /// gone.
            [[nodiscard]] std::shared_ptr<QueueRecorder> last_recorder();

            /**
             * @brief Gives @p command to the device, behind @p dependencies.
             *
             * A command behind a failed one is skipped, and `take_failures` tells of that failure.
             *
             * @param ticket Gets the name of the command.
             * @return The failure of this very command.
             */
            template <Runtime::HoldableCommand Issued>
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

            /// @brief Gives @p command to the device behind @p dependencies alone, so that also in an
            /// in-order queue it waits for no other command, and none for it.
            template <Runtime::HoldableCommand Issued>
            [[nodiscard]] Status issue_beside(const Issued& command,
                                              const Dependencies& dependencies, EventTicket& ticket)
            {
                return issue_in(
                    Place::Beside,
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
                                               Runtime::QueueScratch&>
            [[nodiscard]] Status issue_through(const Give& give, const Dependencies& dependencies,
                                               EventTicket& ticket)
            {
                return issue_in(is_in_order() ? Place::InOrder : Place::AnyLane, give, dependencies,
                                ticket);
            }

            /**
             * @brief Lets @p give issue a command, as `issue_through` does, and holds every command
             *        that follows until it has ended, host tasks included.
             *
             * It waits for @p dependencies and, as @p reach says, for every command so far.
             */
            template <typename Give>
            [[nodiscard]] Status block_through(const Give& give, BarrierReach reach,
                                               const Dependencies& dependencies,
                                               EventTicket& ticket)
            {
                const Place barrier =
                    reach == BarrierReach::Everything ? Place::FullBarrier : Place::Barrier;
                return issue_in(is_in_order() ? Place::InOrder : barrier, give, dependencies,
                                ticket);
            }

            /**
             * @brief Lets @p tasks run @p work behind @p dependencies, and in an in-order queue also
             *        behind every command so far.
             *
             * What follows in an in-order queue waits for its end. In an out-of-order queue it takes
             * no lane, so that nothing waits for it without having asked to. @p ticket gets its name.
             */
            [[nodiscard]] Status run_on_host(Runtime::HostTasks& tasks, Runtime::HostWork work,
                                             const Dependencies& dependencies, EventTicket& ticket);

            /// @brief Returns a mark at or behind the end of the command @p ticket names, or nothing
            /// once the queue knows that it has ended without a failure.
            [[nodiscard]] Result<std::optional<Runtime::Mark>> end_of(const EventTicket& ticket);

            /// @brief Blocks the calling thread until the command @p ticket names has ended.
            /// @return `Status::SelfWait` at once for a command behind the host task that calls.
            [[nodiscard]] Status wait(const EventTicket& ticket);

            /// @brief Blocks the calling thread until every command given so far has ended.
            /// @return `Status::SelfWait` at once for a command behind the host task that calls, and
            /// `Status::GraphMisuse` while the queue has a recorder.
            [[nodiscard]] Status wait_for_all();

            /// @brief Returns whether the command @p ticket names has ended.
            [[nodiscard]] Result<bool> has_ended(const EventTicket& ticket);

            /// @brief Returns how far the device is with the commands given so far.
            [[nodiscard]] DrainState drain_state() override;

            /// @brief Moves up to @p capacity failures known by now to @p failures.
            /// @return How many there were room for.
            [[nodiscard]] std::size_t take_failures(Status* failures, std::size_t capacity);

        private:
            /// @brief Says which lane a command takes and what it waits for beside its dependencies.
            enum class Place : std::uint8_t
            {
                InOrder,     /**< The one lane with an order, behind every command there. */
                AnyLane,     /**< Any lane, behind the last barrier. */
                Beside,      /**< A lane without an order, behind nothing else. */
                Barrier,     /**< As `AnyLane`, and it is the last barrier from now on. */
                FullBarrier, /**< As `Barrier`, behind every command of the queue. */
            };

            /// @brief Names the last barrier of an out-of-order queue.
            struct LastBarrier
            {
                    std::uint64_t number = 0; /**< Counts the barriers. */
                    EventTicket ticket;       /**< Is its name, when there is one. */
            };

            SharedQueue(const QueueDevice& device, QueueSettings settings,
                        const QueueCallbacks& callbacks, RetiredObjects& retired) noexcept;

            /// @brief Issues what @p give gives in the place @p place.
            template <typename Give>
            [[nodiscard]] Status issue_in(Place place, const Give& give,
                                          const Dependencies& dependencies, EventTicket& ticket)
            {
                std::vector<Runtime::Mark> others;
                if (const Status listed = list_others(dependencies, others); listed != Status::Ok)
                {
                    return listed;
                }
                const std::scoped_lock lock(mutex_);
                const Result<std::uint32_t> lane = lane_behind(place, dependencies, others);
                if (!lane)
                {
                    return lane.status();
                }
                const std::uint32_t position = lane.value();
                Runtime::InOrderQueue& queue = lanes_[position].queue();
                const bool is_skipped = queue.status() != Status::Ok;
                const Status given = give(queue, scratches_[position]);
                ticket = {++submissions_, queue.issued(), position};
                if (is_skipped || given == Status::Ok)
                {
                    note_barrier(place, ticket);
                    return Status::Ok;
                }
                static_cast<void>(queue.take_failure());
                return given;
            }

            /// @brief Returns the first lane for commands that wait for their dependencies alone.
            [[nodiscard]] std::uint32_t first_loose_lane() const noexcept;

            /// @brief Adds a new lane.
            Status add_lane();

            /// @brief Adds the marks of @p dependencies, and marks behind its commands in other
            /// queues, to @p marks; it takes their locks one at a time and must hold none.
            Status list_others(const Dependencies& dependencies, std::vector<Runtime::Mark>& marks);

            /// @brief Adds marks behind the commands of @p dependencies in this queue to @p marks,
            /// except for those in the lane @p left_out, if any.
            Status list_own(const Dependencies& dependencies, std::optional<std::uint32_t> left_out,
                            std::vector<Runtime::Mark>& marks);

            /// @brief Returns the lane for a command in the place @p place, put behind @p dependencies,
            /// behind @p others and behind what the place waits for.
            [[nodiscard]] Result<std::uint32_t>
            lane_behind(Place place, const Dependencies& dependencies,
                        const std::vector<Runtime::Mark>& others);

            /// @brief Returns the lane in which a command behind @p dependencies waits for nothing
            /// else that the host has yet to do; in an in-order queue that is a lane beside the
            /// commands with an order.
            [[nodiscard]] Result<std::uint32_t> loose_lane_for(Place place,
                                                               const Dependencies& dependencies);

            /// @brief Returns a lane a command in the place @p place can take without dependencies.
            [[nodiscard]] Result<std::uint32_t> free_lane(Place place);

            /// @brief Returns whether a command in the place @p place that takes @p lane waits for
            /// nothing the host has yet to do, but for barriers where the place is behind them.
            [[nodiscard]] static bool takes_loose(Place place, QueueLane& lane) noexcept;

            /// @brief Puts the lane @p lane behind the last barrier, once.
            [[nodiscard]] Status put_behind_barrier(std::uint32_t lane);

            /// @brief Makes the command @p ticket names, given in the place @p place, the last
            /// barrier if it is one.
            void note_barrier(Place place, const EventTicket& ticket) noexcept;

            /// @brief Returns a mark behind the command @p ticket names, or nothing once it has
            /// ended without a failure.
            [[nodiscard]] Result<std::optional<Runtime::Mark>>
            mark_behind(const EventTicket& ticket);

            /// @brief Adds marks behind every command that may not have ended to @p marks, except for
            /// those in the lane @p left_out, if any.
            Status list_all(std::optional<std::uint32_t> left_out,
                            std::vector<Runtime::Mark>& marks);

            /// @brief Moves the failures the commands have shown by now to the list.
            void gather();

            QueueDevice device_;
            QueueSettings settings_;
            QueueCallbacks callbacks_;
            RetiredObjects& retired_;
            std::atomic<std::uint32_t> shares_{1};
            std::mutex mutex_;
            std::atomic<bool> is_recording_{false};
            std::shared_ptr<QueueRecorder> recorder_;
            std::weak_ptr<QueueRecorder> last_recorder_;
            std::vector<QueueLane> lanes_;
            // It frees through the lanes, so it ends before them.
            std::vector<Runtime::QueueScratch> scratches_;
            HostTaskMarks host_tasks_;
            std::vector<Status> failures_;
            std::uint64_t submissions_ = 0;
            std::uint32_t next_lane_ = 0;
            LastBarrier barrier_;
    };
} // namespace SushiSYCL::Api
