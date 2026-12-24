/**************************************************************************/
/* met_needs.cpp                                                          */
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
 * @file met_needs.cpp
 * @brief Compares what a kernel asks of a device with the device's facts.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#include "met_needs.hpp"

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/backend_interface/device_flag.hpp>
#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_info/device_query.hpp>
#include <SushiSYCL/group_progress/progress_queries.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns whether @p device has sub-groups of @p size work-items.
        bool has_sub_group_size(const Runtime::Device& device, std::uint64_t size)
        {
            const Result<std::vector<std::uint64_t>> sizes =
                Runtime::ask(device, Runtime::K_SUB_GROUP_SIZES);
            return sizes && std::ranges::contains(sizes.value(), size);
        }

        /// @brief Returns whether @p device promises at least @p needed where @p question asks.
        bool promises(const Runtime::Device& device,
                      const Runtime::DeviceQuery<std::uint64_t>& question, std::uint8_t needed)
        {
            const Result<std::uint64_t> promised = Runtime::ask(device, question);
            return needed == 0 || (promised && promised.value() >= needed);
        }
    } // namespace

    Status check_needs(const Runtime::Device& device, const DeviceNeeds& needs)
    {
        const std::span<const char* const> flags(needs.flags, needs.flag_count);
        const bool has_everything =
            (needs.sub_group_size == 0 || has_sub_group_size(device, needs.sub_group_size)) &&
            std::ranges::all_of(flags,
                                [&device](const char* flag)
                                {
                                    const Result<bool> answer =
                                        Runtime::ask_flag(device, Runtime::DeviceQuery<bool>(flag));
                                    return answer && answer.value();
                                });
        if (!has_everything)
        {
            return Status::Unsupported;
        }
        const ProgressNeeds& progress = needs.progress;
        return promises(device, Runtime::K_WORK_GROUP_PROGRESS, progress.work_group) &&
                       promises(device, Runtime::K_SUB_GROUP_PROGRESS, progress.sub_group) &&
                       promises(device, Runtime::K_WORK_ITEM_PROGRESS, progress.work_item)
                   ? Status::Ok
                   : Status::WeakerProgress;
    }
} // namespace SushiSYCL::Api
