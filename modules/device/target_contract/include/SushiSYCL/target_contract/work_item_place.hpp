/**************************************************************************/
/* work_item_place.hpp                                                    */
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
 * @file work_item_place.hpp
 * @brief Declares where a work-item stands among the work-groups of a launch.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /**
     * @brief Holds the indices of a work-item; the last entry varies fastest.
     *
     * A launch of fewer than three dimensions uses the last entries and has 0 in the others.
     */
    struct WorkItemPlace
    {
            std::uint64_t group[3]; /**< Holds the indices of the work-group in the launch. */
            std::uint64_t local[3]; /**< Holds the indices of the work-item in its group. */
    };
} // namespace SushiSYCL
