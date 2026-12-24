/**************************************************************************/
/* recording_graphs.hpp                                                   */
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
 * @file recording_graphs.hpp
 * @brief Declares graphs that are only written down.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <variant>

#include <SushiSYCL/gpu_driver/node_graph_calls.hpp>

#include "driver_record.hpp"

/// @brief Answers from a `DriverRecord` and writes down every node, numbered from 1 in its graph.
class RecordingGraphs final : public SushiSYCL::GpuBackend::NodeGraphCalls
{
        using Status = SushiSYCL::Status;
        using GraphHandle = SushiSYCL::GpuBackend::GraphHandle;
        using NodeHandle = SushiSYCL::GpuBackend::NodeHandle;
        using GraphLaunchHandle = SushiSYCL::GpuBackend::GraphLaunchHandle;
        using DriverCommand = SushiSYCL::GpuBackend::DriverCommand;
        template <typename Value>
        using Result = SushiSYCL::Result<Value>;

    public:
        /// @brief Writes to @p record.
        explicit RecordingGraphs(DriverRecord& record) : record_(record)
        {
        }

        Result<GraphHandle> create_graph() override
        {
            nodes_ = 0;
            return record_.create<GraphHandle>("create_graph");
        }

        void destroy_graph(GraphHandle) noexcept override
        {
            static_cast<void>(record_.note("destroy_graph"));
        }

        Result<NodeHandle> add_node(GraphHandle, const DriverCommand& command,
                                    std::span<const NodeHandle> earlier) override
        {
            std::string details = text_of(command);
            for (const NodeHandle node : earlier)
            {
                details += " <" + std::to_string(static_cast<std::uintptr_t>(node));
            }
            const Status status = record_.note("add_node", details);
            if (status != Status::Ok)
            {
                return status;
            }
            return static_cast<NodeHandle>(++nodes_);
        }

        Result<GraphLaunchHandle> prepare(GraphHandle) override
        {
            return record_.create<GraphLaunchHandle>("prepare");
        }

        void destroy_launch(GraphLaunchHandle) noexcept override
        {
            static_cast<void>(record_.note("destroy_launch"));
        }

        bool can_replace(const DriverCommand&, const DriverCommand&) override
        {
            return record_.replaces_commands;
        }

        Status replace(GraphLaunchHandle, NodeHandle node, const DriverCommand& command) override
        {
            return record_.note("replace", " " + std::to_string(static_cast<std::uintptr_t>(node)) +
                                               text_of(command));
        }

        Status launch(GraphLaunchHandle, SushiSYCL::GpuBackend::StreamHandle) override
        {
            return record_.note("launch_graph");
        }

    private:
        /// @brief Writes a command as text, after a space.
        struct Text
        {
                std::string operator()(std::monostate) const
                {
                    return " nothing";
                }

                std::string operator()(const SushiSYCL::GpuBackend::GridLaunch& launch) const
                {
                    return " launch " + std::to_string(launch.counts[2]);
                }

                std::string operator()(const SushiSYCL::GpuBackend::ByteCopy& copy) const
                {
                    return " copy " + std::to_string(copy.size);
                }

                std::string operator()(const SushiSYCL::GpuBackend::RowCopy& rows) const
                {
                    return " rows " + std::to_string(rows.row_count);
                }

                std::string operator()(const SushiSYCL::GpuBackend::ByteSet& set) const
                {
                    return " set " + std::to_string(set.count);
                }
        };

        /// @brief Returns @p command as text.
        static std::string text_of(const DriverCommand& command)
        {
            return std::visit(Text{}, command);
        }

        DriverRecord& record_;
        std::uintptr_t nodes_ = 0;
};
