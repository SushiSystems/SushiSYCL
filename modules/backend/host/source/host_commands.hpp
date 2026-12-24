/**************************************************************************/
/* host_commands.hpp                                                      */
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
 * @file host_commands.hpp
 * @brief Declares the commands a host stream keeps until a worker runs them.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <variant>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/backend_interface/strided_copy.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>
#include <SushiSYCL/work_group_runner/work_group_runner.hpp>

#include "host_marker.hpp"
#include "host_workers.hpp"
#include "stream_progress.hpp"

namespace SushiSYCL::HostBackend
{
    class ResidentGroups;

    /// @brief Runs a kernel over a range.
    struct RangeCommand
    {
            TargetHost::RangeInvoker run;       /**< Runs a chunk of the range. */
            const void* argument;               /**< Points to the stream's copy of the kernel. */
            std::array<std::uint64_t, 3> range; /**< Counts the items; the last varies fastest. */
    };

    /// @brief Runs a kernel with work-groups.
    struct GroupCommand : GroupLaunch
    {
            std::array<std::uint64_t, 3> groups; /**< Counts the groups; the last varies fastest. */
    };

    /// @brief Runs a kernel whose work-groups wait for each other.
    struct ResidentGroupCommand : GroupCommand
    {
            ResidentGroups* residents; /**< Runs all of them at once. */
    };

    /// @brief Copies bytes.
    struct CopyCommand
    {
            void* destination;  /**< Points to the first byte written. */
            const void* source; /**< Points to the first byte read. */
            std::size_t size;   /**< Counts the bytes. */
    };

    /// @brief Writes a small element over and over.
    struct SetCommand
    {
            void* destination;           /**< Points to the first element. */
            Runtime::SetPattern pattern; /**< Holds the element. */
            std::size_t count;           /**< Counts the elements. */
    };

    /// @brief Waits for a point of a stream.
    struct WaitCommand
    {
            std::shared_ptr<StreamProgress> progress; /**< Is the progress of that stream. */
            std::uint64_t count;                      /**< Counts its commands before the point. */
    };

    /// @brief Marks a point of the stream itself.
    struct RecordCommand
    {
            std::uint64_t count;              /**< Counts the commands up to this one. */
            std::shared_ptr<MarkerTime> time; /**< Receives the time; null without one. */
    };

    /// @brief Holds any command of a host stream.
    using HostCommand = std::variant<RangeCommand, GroupCommand, ResidentGroupCommand, CopyCommand,
                                     Runtime::StridedCopy, SetCommand, WaitCommand, RecordCommand>;

    /// @brief Runs @p command on @p worker and the idle ones.
    void run_command(const RangeCommand& command, HostWorker& worker);

    /// @brief Runs @p command on @p worker and the idle ones, each group on one of them.
    void run_command(const GroupCommand& command, HostWorker& worker);

    /// @brief Runs @p command on threads of its own while the calling thread waits.
    void run_command(const ResidentGroupCommand& command, HostWorker& worker);

    /// @brief Runs @p command on the calling thread.
    void run_command(const CopyCommand& command, HostWorker& worker);

    /// @brief Runs @p command on the calling thread.
    void run_command(const Runtime::StridedCopy& command, HostWorker& worker);

    /// @brief Runs @p command on the calling thread.
    void run_command(const SetCommand& command, HostWorker& worker);
} // namespace SushiSYCL::HostBackend
