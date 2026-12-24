/**************************************************************************/
/* driver_record.hpp                                                      */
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
 * @file driver_record.hpp
 * @brief Declares what a driver of the tests writes down.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SushiSYCL/gpu_driver/stream_calls.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

/// @brief Holds what a test reads after the driver is gone, and what the driver answers.
struct DriverRecord
{
        std::vector<std::string> calls; /**< Lists the calls in order. */
        std::map<std::string, SushiSYCL::Status>
            failures;                             /**< Names the calls that fail, and how. */
        SushiSYCL::GpuBackend::GridLaunch launch; /**< Is the last launch. */
        SushiSYCL::GpuBackend::RowCopy rows;      /**< Is the last copy of rows. */
        std::vector<std::byte> memory = std::vector<std::byte>(4096); /**< Serves allocations. */
        std::size_t next_block = 64;              /**< Is where the next one starts. */
        float milliseconds = 0;                   /**< Is the time between any two events. */
        bool has_memory_pools = true;             /**< Says there is ordered memory. */
        bool launches_together = true;            /**< Says groups can run at once. */
        std::uint64_t resident_groups = 8;        /**< Is how many of them do. */
        bool is_event_reached = true;             /**< Answers for every event. */
        std::optional<std::size_t> argument_size; /**< Is what every kernel takes. */
        std::string refused_code = "refused";     /**< Is code no device of the test runs. */
        bool shares_with_others = true;           /**< Says it imports, and reaches peers. */
        bool reaches_peers = true;                /**< Answers whether a peer's memory opens. */
        bool has_graphs = true;                   /**< Says it runs a graph at once. */
        bool replaces_commands = true;            /**< Says a node of a graph can change. */
        std::uintptr_t last_handle = 0;           /**< Is the last handle given out. */

        /// @brief Writes @p call down and returns how it ends.
        SushiSYCL::Status note(const std::string& call, const std::string& details = {})
        {
            calls.push_back(call + details);
            const auto failure = failures.find(call);
            return failure == failures.end() ? SushiSYCL::Status::Ok : failure->second;
        }

        /// @brief Writes @p call down and returns a new handle or its failure.
        template <typename Handle>
        SushiSYCL::Result<Handle> create(const std::string& call, const std::string& details = {})
        {
            const SushiSYCL::Status status = note(call, details);
            if (status != SushiSYCL::Status::Ok)
            {
                return status;
            }
            return static_cast<Handle>(++last_handle);
        }

        /// @brief Writes @p call down and returns a block 64 bytes behind the last one, or its
        /// failure.
        SushiSYCL::Result<void*> allocate(const std::string& call, std::size_t size)
        {
            const SushiSYCL::Status status = note(call, " " + std::to_string(size));
            if (status != SushiSYCL::Status::Ok)
            {
                return status;
            }
            const auto start = reinterpret_cast<std::uintptr_t>(memory.data());
            const std::size_t padding = (64 - start % 64) % 64;
            void* const block = memory.data() + padding + next_block;
            next_block += 64;
            return block;
        }

        /// @brief Returns the place of @p block among the allocations, counted from 1.
        std::string place_of(const void* block) const
        {
            const auto distance = static_cast<const std::byte*>(block) - memory.data();
            return " " + std::to_string(distance / 64);
        }
};
