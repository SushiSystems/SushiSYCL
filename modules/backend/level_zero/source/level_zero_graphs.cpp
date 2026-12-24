/**************************************************************************/
/* level_zero_graphs.cpp                                                  */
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
 * @file level_zero_graphs.cpp
 * @brief Implements LevelZeroGraphs.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_graphs.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <variant>
#include <vector>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/level_zero/level_zero_status.hpp>

#include "command_stream.hpp"
#include "event_pool.hpp"
#include "level_zero_errors.hpp"
#include "list_commands.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    using GpuBackend::DriverGraph;

    namespace
    {
        /// @brief Gives the command of a node to a list.
        struct AppendCommand
        {
                ListCommands& list; /**< Takes the command. */

                Status operator()(std::monostate /*nothing*/) const
                {
                    return Status::Ok;
                }

                Status operator()(const GpuBackend::GridLaunch& launch) const
                {
                    return list.launch(launch);
                }

                Status operator()(const GpuBackend::ByteCopy& copy) const
                {
                    return list.copy(copy);
                }

                Status operator()(const GpuBackend::RowCopy& rows) const
                {
                    return list.copy_rows(rows);
                }

                Status operator()(const GpuBackend::ByteSet& set) const
                {
                    return list.set(set);
                }
        };

        /// @brief Is a filled command list and its last run.
        struct FilledList
        {
                void* list = nullptr;           /**< Is the list. */
                std::shared_ptr<EventUse> done; /**< Is reached at the end of its last run. */
        };

        /**
         * @brief Owns the command lists that hold one graph.
         *
         * A list must not be given again while the device still runs it, so launches that follow
         * each other closely take lists with the same commands in turn.
         */
        class LevelZeroGraph final : public GpuBackend::BuiltGraph
        {
            public:
                /// @brief Holds @p graph in lists described by @p description.
                LevelZeroGraph(std::shared_ptr<LevelZeroContext> context, void* device,
                               const ListDescription& description, const DriverGraph& graph)
                    : context_(std::move(context)),
                      device_(device),
                      description_(description),
                      graph_(graph)
                {
                    lists_.reserve(K_MOST_LISTS);
                }

                LevelZeroGraph(const LevelZeroGraph&) = delete;
                LevelZeroGraph& operator=(const LevelZeroGraph&) = delete;
                LevelZeroGraph(LevelZeroGraph&&) = delete;
                LevelZeroGraph& operator=(LevelZeroGraph&&) = delete;

                ~LevelZeroGraph() override
                {
                    for (const FilledList& filled : lists_)
                    {
                        destroy(filled.list);
                    }
                }

                /// @brief Fills a list and puts it in front of the others.
                Status add_list()
                {
                    void* list = nullptr;
                    const Status created =
                        checked("zeCommandListCreate",
                                context_->api().list_create(context_->handle(), device_,
                                                            &description_, &list));
                    if (created != Status::Ok)
                    {
                        return created;
                    }
                    const Status filled = fill(list);
                    if (filled != Status::Ok)
                    {
                        destroy(list);
                        return filled;
                    }
                    lists_.insert(lists_.begin(), FilledList{list, nullptr});
                    return Status::Ok;
                }

                Status launch(GpuBackend::StreamHandle stream) override
                {
                    const Status ready = free_front();
                    if (ready != Status::Ok)
                    {
                        return ready;
                    }
                    Result<std::shared_ptr<EventUse>> done = context_->events().take();
                    if (!done)
                    {
                        return done.status();
                    }
                    FilledList& front = lists_.front();
                    const Status given = GpuBackend::object_of<CommandStream*>(stream)->run(
                        front.list, *done.value());
                    if (done.value()->is_given)
                    {
                        front.done = std::move(done).value();
                        std::ranges::rotate(lists_, lists_.begin() + 1);
                    }
                    return given;
                }

                Status update(const DriverGraph& /*now*/, const DriverGraph& /*next*/) override
                {
                    return Status::Unsupported;
                }

            private:
                /// @brief Counts the runs that wait at most before the host waits for one to end.
                static constexpr std::size_t K_MOST_LISTS = 4;

                /// @brief Destroys @p list, which no run needs.
                void destroy(void* list) noexcept
                {
                    static_cast<void>(
                        checked("zeCommandListDestroy", context_->api().list_destroy(list)));
                }

                /// @brief Gives the commands of the graph to @p list and closes it.
                Status fill(void* list)
                {
                    ListCommands commands(context_->api(), list);
                    for (const GpuBackend::DriverNode& node : graph_.nodes)
                    {
                        const Status given = std::visit(AppendCommand{commands}, node.command);
                        if (given != Status::Ok)
                        {
                            return given;
                        }
                    }
                    return checked("zeCommandListClose", context_->api().list_close(list));
                }

                /// @brief Sees to it that no run needs the list in front.
                Status free_front()
                {
                    // Runs end in the order they were given, so the oldest one says it for all.
                    const std::shared_ptr<EventUse>& oldest = lists_.front().done;
                    const int error =
                        oldest == nullptr ? 0 : context_->api().event_query(oldest->event);
                    if (error != K_NOT_READY)
                    {
                        return checked("zeEventQueryStatus", error);
                    }
                    return lists_.size() < K_MOST_LISTS
                               ? add_list()
                               : checked("zeEventHostSynchronize",
                                         context_->api().event_synchronize(oldest->event,
                                                                           K_NO_TIME_LIMIT));
                }

                std::shared_ptr<LevelZeroContext> context_;
                void* device_;
                ListDescription description_;
                const DriverGraph& graph_;
                std::vector<FilledList> lists_;
        };
    } // namespace

    LevelZeroGraphs::LevelZeroGraphs(std::shared_ptr<LevelZeroContext> context, void* device,
                                     std::uint32_t queue_group) noexcept
        : context_(std::move(context)), device_(device), queue_group_(queue_group)
    {
    }

    Result<std::unique_ptr<GpuBackend::BuiltGraph>> LevelZeroGraphs::build(const DriverGraph& graph)
    {
        ListDescription description;
        description.ordinal = queue_group_;
        description.flags = K_LIST_IN_ORDER;
        auto built = std::make_unique<LevelZeroGraph>(context_, device_, description, graph);
        const Status filled = built->add_list();
        if (filled != Status::Ok)
        {
            return filled;
        }
        return std::unique_ptr<GpuBackend::BuiltGraph>(std::move(built));
    }
} // namespace SushiSYCL::LevelZeroBackend
