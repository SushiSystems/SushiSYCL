/**************************************************************************/
/* host_commands.cpp                                                      */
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
 * @file host_commands.cpp
 * @brief Defines the kernels, copies and sets of a host stream.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_commands.hpp"

#include <algorithm>
#include <cstring>

#include "range_chunks.hpp"
#include "resident_groups.hpp"

namespace SushiSYCL::HostBackend
{
    namespace
    {
        /// @brief Writes the element @p bits @p count times.
        template <typename Element>
        void fill(void* destination, std::uint32_t bits, std::size_t count)
        {
            std::fill_n(static_cast<Element*>(destination), count, static_cast<Element>(bits));
        }
    } // namespace

    void run_command(const RangeCommand& command, HostWorker& worker)
    {
        const std::uint64_t items = command.range[0] * command.range[1] * command.range[2];
        const std::uint64_t chunks =
            std::min(items, range_chunks_for(worker.thread.thread_count()));
        if (chunks == 0)
        {
            return;
        }
        // The first `longer` chunks hold one item more than the others.
        const std::uint64_t size = items / chunks;
        const std::uint64_t longer = items % chunks;
        worker.thread.run_chunks(
            chunks,
            [&command, size, longer](std::uint64_t chunk, std::uint32_t)
            {
                const std::uint64_t first = chunk * size + std::min(chunk, longer);
                const std::uint64_t count = size + (chunk < longer ? 1 : 0);
                command.run(
                    command.argument,
                    {{command.range[0], command.range[1], command.range[2]}, first, first + count});
            });
    }

    void run_command(const GroupCommand& command, HostWorker& worker)
    {
        const auto& [slices, rows, columns] = command.groups;
        worker.thread.run_chunks(
            slices * rows * columns,
            [&command, &worker, rows, columns](std::uint64_t group, std::uint32_t thread)
            {
                worker.workers.group_runner(thread).run(
                    command, {group / columns / rows, group / columns % rows, group % columns});
            });
    }

    void run_command(const ResidentGroupCommand& command, HostWorker& /*worker*/)
    {
        command.residents->run(command);
    }

    void run_command(const CopyCommand& command, HostWorker& /*worker*/)
    {
        if (command.size != 0)
        {
            std::memcpy(command.destination, command.source, command.size);
        }
    }

    void run_command(const Runtime::StridedCopy& command, HostWorker& worker)
    {
        for (std::size_t slice = 0; slice < command.slice_count; ++slice)
        {
            for (std::size_t row = 0; row < command.row_count; ++row)
            {
                const std::size_t written =
                    slice * command.destination_slice_stride + row * command.destination_row_stride;
                const std::size_t read =
                    slice * command.source_slice_stride + row * command.source_row_stride;
                run_command(CopyCommand{static_cast<std::byte*>(command.destination) + written,
                                        static_cast<const std::byte*>(command.source) + read,
                                        command.row_size},
                            worker);
            }
        }
    }

    void run_command(const SetCommand& command, HostWorker& /*worker*/)
    {
        switch (command.pattern.size)
        {
            case 1:
                fill<std::uint8_t>(command.destination, command.pattern.bits, command.count);
                break;
            case 2:
                fill<std::uint16_t>(command.destination, command.pattern.bits, command.count);
                break;
            default:
                fill<std::uint32_t>(command.destination, command.pattern.bits, command.count);
                break;
        }
    }
} // namespace SushiSYCL::HostBackend
