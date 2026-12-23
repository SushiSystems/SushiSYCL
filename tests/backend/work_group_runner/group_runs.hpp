/**************************************************************************/
/* group_runs.hpp                                                         */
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
 * @file group_runs.hpp
 * @brief Runs a callable over work-groups on the calling thread.
 * @author Mustafa Garip
 * @see tests/backend/work_group_runner/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_host/host_kernel.hpp>
#include <SushiSYCL/work_group_runner/work_group_runner.hpp>

/// @brief Says which groups a test runs.
struct GroupRuns
{
        std::array<std::uint64_t, 3> local; /**< Counts the work-items of a group. */
        std::uint64_t groups = 1;           /**< Counts the groups, all in the last dimension. */
        std::size_t dynamic_local_size = 0; /**< Counts the bytes of dynamic local memory. */
};

/// @brief Calls @p kernel with the `WorkItemPlace` of every work-item of @p runs.
template <typename Kernel>
void run_groups(SushiSYCL::HostBackend::WorkGroupRunner& runner, const GroupRuns& runs,
                const Kernel& kernel)
{
    const SushiSYCL::HostBackend::GroupLaunch launch{
        &SushiSYCL::TargetHost::run_group_items<Kernel>, &kernel, runs.local,
        runs.dynamic_local_size};
    for (std::uint64_t group = 0; group < runs.groups; ++group)
    {
        runner.run(launch, {0, 0, group});
    }
}
