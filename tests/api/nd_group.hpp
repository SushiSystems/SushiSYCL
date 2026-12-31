/**************************************************************************/
/* nd_group.hpp                                                           */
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
 * @file nd_group.hpp
 * @brief Runs a callable that takes an nd_item over one work-group on the calling thread.
 * @author Mustafa Garip
 * @see tests/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/index_space/nd_item.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>

#include "one_group.hpp"

/// @brief Returns what @p kernel returns for the `sycl::nd_item<1>` of each work-item of one group.
/// @param dynamic_local_size Counts the bytes of dynamic local memory the group gets.
template <typename Kernel>
auto results_of_items(std::size_t size, const Kernel& kernel, std::size_t dynamic_local_size = 0)
{
    return results_in_group(
        size,
        [&kernel, size](std::uint64_t item)
        {
            return kernel(sycl::nd_item<1>(sycl::nd_range<1>(size, size), 1, 0,
                                           static_cast<std::size_t>(item)));
        },
        dynamic_local_size);
}
