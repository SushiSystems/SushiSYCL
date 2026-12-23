/**************************************************************************/
/* group_scope.hpp                                                        */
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
 * @file group_scope.hpp
 * @brief Names the two groups a work-item belongs to.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /// @brief Says which work-items take part in a barrier or an exchange of values.
    enum class GroupScope : std::uint32_t
    {
        WorkGroup, /**< Those of the work-group. */
        SubGroup,  /**< Those of the sub-group. */
    };
} // namespace SushiSYCL
