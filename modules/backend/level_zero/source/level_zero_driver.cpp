/**************************************************************************/
/* level_zero_driver.cpp                                                  */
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
 * @file level_zero_driver.cpp
 * @brief Asks an Intel GPU what it can do and puts its driver together.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_driver.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "device_clock.hpp"
#include "driver_extensions.hpp"
#include "importable_kinds.hpp"
#include "level_zero_cooperation.hpp"
#include "level_zero_errors.hpp"
#include "level_zero_events.hpp"
#include "level_zero_external_memory.hpp"
#include "level_zero_external_semaphores.hpp"
#include "level_zero_graphs.hpp"
#include "level_zero_memory.hpp"
#include "level_zero_modules.hpp"
#include "level_zero_streams.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    namespace
    {
        /// @brief Is a group of engines of a device.
        struct QueueGroup
        {
                std::uint32_t ordinal = 0; /**< Is its place among the groups. */
                std::uint32_t flags = 0;   /**< Says what its engines do. */
        };

        /// @brief Finds the first group of engines of @p device that computes.
        Result<QueueGroup> find_queue_group(const LevelZeroApi& api, void* device)
        {
            std::uint32_t count = 0;
            Status status = call(api.device_get_queue_groups, device, &count, nullptr);
            std::vector<QueueGroupProperties> groups(status == Status::Ok ? count : 0);
            if (status == Status::Ok)
            {
                status = call(api.device_get_queue_groups, device, &count, groups.data());
            }
            if (status != Status::Ok)
            {
                return status;
            }
            const auto found =
                std::ranges::find_if(groups,
                                     [](const QueueGroupProperties& group)
                                     {
                                         return (group.flags & K_GROUP_COMPUTES) != 0;
                                     });
            if (found == groups.end())
            {
                return Status::Unsupported;
            }
            return QueueGroup{static_cast<std::uint32_t>(found - groups.begin()), found->flags};
        }

        /// @brief Returns the largest launch @p compute allows.
        Runtime::GridLimits limits_of(const DeviceComputeProperties& compute) noexcept
        {
            constexpr std::uint64_t K_NO_LIMIT = ~std::uint64_t{0};
            return {{compute.group_counts[2], compute.group_counts[1], compute.group_counts[0]},
                    {K_NO_LIMIT, K_NO_LIMIT, K_NO_LIMIT}};
        }

        /// @brief Returns whether @p driver runs lists that were filled before.
        bool runs_lists(const LevelZeroApi& api, void* driver)
        {
            return api.list_append_lists && has_extension(api, driver, K_LIST_APPEND_EXTENSION);
        }
    } // namespace

    Result<GpuBackend::GpuDriver> open_level_zero_driver(std::shared_ptr<LevelZeroContext> context,
                                                         void* device)
    {
        const LevelZeroApi& api = context->api();
        const Result<QueueGroup> found = find_queue_group(api, device);
        if (!found)
        {
            return found.status();
        }
        DeviceProperties properties;
        DeviceComputeProperties compute;
        Status status = call(api.device_get_properties, device, &properties);
        if (status == Status::Ok)
        {
            status = call(api.device_get_compute_properties, device, &compute);
        }
        if (status != Status::Ok)
        {
            return status;
        }
        const QueueGroup engines = found.value();
        const DeviceClock clock{std::max<std::uint64_t>(properties.timer_frequency, 1),
                                properties.timer_bits};
        GpuBackend::GpuDriver driver;
        driver.streams = std::make_unique<LevelZeroStreams>(context, device, engines.ordinal,
                                                            limits_of(compute));
        driver.events = std::make_unique<LevelZeroEvents>(context, clock);
        driver.memory = std::make_unique<LevelZeroMemory>(context, device);
        driver.modules = std::make_unique<LevelZeroModules>(context, device);
        if ((engines.flags & K_GROUP_COOPERATES) != 0)
        {
            driver.cooperation = std::make_unique<LevelZeroCooperation>();
        }
        if (!importable_memory(api, device).empty())
        {
            driver.external_memory = std::make_unique<LevelZeroExternalMemory>(context, device);
        }
        if (!importable_semaphores(api, context->driver()).empty())
        {
            driver.external_semaphores =
                std::make_unique<LevelZeroExternalSemaphores>(context, device);
        }
        if (runs_lists(api, context->driver()))
        {
            driver.graphs = std::make_unique<LevelZeroGraphs>(context, device, engines.ordinal);
        }
        return driver;
    }
} // namespace SushiSYCL::LevelZeroBackend
