/**************************************************************************/
/* one_group.hpp                                                          */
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
 * @file one_group.hpp
 * @brief Runs a callable as the kernel of one work-group on the calling thread.
 * @author Mustafa Garip
 * @see tests/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>
#include <SushiSYCL/work_group_runner/work_group_runner.hpp>

/// @brief Returns what @p kernel returns for each work-item of one group of @p size; it receives the
/// number of the work-item.
/// @param dynamic_local_size Counts the bytes of dynamic local memory the group gets.
template <typename Kernel>
auto results_in_group(std::uint64_t size, const Kernel& kernel, std::size_t dynamic_local_size = 0)
{
    using Answer = decltype(kernel(std::uint64_t{}));
    std::vector<Answer> results(size);
    const auto item = [&](const SushiSYCL::WorkItemPlace& place)
    {
        results[place.local[2]] = kernel(place.local[2]);
    };
    using Item = decltype(item);
    SushiSYCL::HostBackend::WorkGroupRunner runner;
    runner.run(
        {&SushiSYCL::TargetHost::run_group_items<Item>, &item, {1, 1, size}, dynamic_local_size},
        {0, 0, 0});
    return results;
}
