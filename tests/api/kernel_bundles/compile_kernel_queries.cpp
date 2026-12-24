/**************************************************************************/
/* compile_kernel_queries.cpp                                             */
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
 * @file compile_kernel_queries.cpp
 * @brief Checks what each question reads from the facts of a kernel.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel_queries.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace questions = sycl::info::kernel_device_specific;

namespace KernelQueriesChecks
{
    /// @brief Is a kernel of up to 100 work-items in sub-groups of 32.
    inline constexpr SushiSYCL::Runtime::KernelFacts K_FACTS{100, 16, 32, 48};
} // namespace KernelQueriesChecks

using KernelQueriesChecks::K_FACTS;

static_assert(questions::work_group_size::read(K_FACTS) == 100);
static_assert(questions::preferred_work_group_size_multiple::read(K_FACTS) == 16);
static_assert(questions::private_mem_size::read(K_FACTS) == 48);
static_assert(questions::max_sub_group_size::read(K_FACTS) == 32);
static_assert(questions::max_num_sub_groups::read(K_FACTS) == 4, "The last one may be smaller.");
static_assert(std::is_same_v<questions::work_group_size::return_type, std::size_t>);
static_assert(std::is_same_v<questions::max_sub_group_size::return_type, std::uint32_t>);
