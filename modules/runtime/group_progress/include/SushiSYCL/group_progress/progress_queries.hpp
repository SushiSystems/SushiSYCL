/**************************************************************************/
/* progress_queries.hpp                                                   */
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
 * @file progress_queries.hpp
 * @brief Names the questions how surely the parts of a launch go on.
 * @author Mustafa Garip
 * @see modules/runtime/group_progress/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks for the `ProgressGuarantee` of the work-groups of any launch.
    inline constexpr DeviceQuery<std::uint64_t> K_WORK_GROUP_PROGRESS{"work_group_progress"};

    /// @brief Asks for the `ProgressGuarantee` of the sub-groups of a running work-group.
    inline constexpr DeviceQuery<std::uint64_t> K_SUB_GROUP_PROGRESS{"sub_group_progress"};

    /// @brief Asks for the `ProgressGuarantee` of the work-items of a running sub-group.
    inline constexpr DeviceQuery<std::uint64_t> K_WORK_ITEM_PROGRESS{"work_item_progress"};
} // namespace SushiSYCL::Runtime
