/**************************************************************************/
/* list_commands.cpp                                                      */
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
 * @file list_commands.cpp
 * @brief Implements ListCommands.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "list_commands.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "level_zero_errors.hpp"
#include "level_zero_kernel.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    ListCommands::ListCommands(const LevelZeroApi& api, void* list) noexcept
        : api_(api), list_(list)
    {
    }

    Status ListCommands::launch(const GpuBackend::GridLaunch& launch)
    {
        return GpuBackend::object_of<LevelZeroKernel*>(launch.kernel)->launch(list_, launch);
    }

    Status ListCommands::copy(const GpuBackend::ByteCopy& copy)
    {
        return checked(
            "zeCommandListAppendMemoryCopy",
            api_.list_copy(list_, copy.destination, copy.source, copy.size, nullptr, 0, nullptr));
    }

    Status ListCommands::copy_rows(const GpuBackend::RowCopy& rows)
    {
        // A region counts its rows in 32 bits, so more of them take another command.
        constexpr std::size_t K_MOST_ROWS = std::numeric_limits<std::uint32_t>::max();
        for (std::size_t first = 0; first < rows.row_count; first += K_MOST_ROWS)
        {
            CopyRegion region;
            region.width = static_cast<std::uint32_t>(rows.row_size);
            region.height =
                static_cast<std::uint32_t>(std::min(rows.row_count - first, K_MOST_ROWS));
            const Status status = checked(
                "zeCommandListAppendMemoryCopyRegion",
                api_.list_copy_region(
                    list_,
                    static_cast<std::byte*>(rows.destination) + first * rows.destination_stride,
                    &region, static_cast<std::uint32_t>(rows.destination_stride), 0,
                    static_cast<const std::byte*>(rows.source) + first * rows.source_stride,
                    &region, static_cast<std::uint32_t>(rows.source_stride), 0, nullptr, 0,
                    nullptr));
            if (status != Status::Ok)
            {
                return status;
            }
        }
        return Status::Ok;
    }

    Status ListCommands::set(const GpuBackend::ByteSet& set)
    {
        return checked("zeCommandListAppendMemoryFill",
                       api_.list_fill(list_, set.destination, &set.pattern.bits, set.pattern.size,
                                      set.count * set.pattern.size, nullptr, 0, nullptr));
    }
} // namespace SushiSYCL::LevelZeroBackend
