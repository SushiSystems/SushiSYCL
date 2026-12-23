/**************************************************************************/
/* host_workers.cpp                                                       */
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
 * @file host_workers.cpp
 * @brief Defines the threads of a host context.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_workers.hpp"

namespace SushiSYCL::HostBackend
{
    namespace
    {
        /// @brief Returns @p count runners.
        std::vector<std::unique_ptr<WorkGroupRunner>> make_runners(std::uint32_t count)
        {
            std::vector<std::unique_ptr<WorkGroupRunner>> runners;
            runners.reserve(count);
            for (std::uint32_t index = 0; index < count; ++index)
            {
                runners.push_back(std::make_unique<WorkGroupRunner>());
            }
            return runners;
        }
    } // namespace

    HostWorkers::HostWorkers(std::uint32_t count)
        : group_runners_(make_runners(count)), pool_(count)
    {
    }

    WorkerPool& HostWorkers::pool() noexcept
    {
        return pool_;
    }

    WorkGroupRunner& HostWorkers::group_runner(std::uint32_t thread) noexcept
    {
        return *group_runners_[thread];
    }
} // namespace SushiSYCL::HostBackend
