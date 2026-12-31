/**************************************************************************/
/* item_indices.hpp                                                       */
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
 * @file item_indices.hpp
 * @brief Declares the indices of a work-item in a plain range.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /// @brief Holds the indices of a work-item; those of missing dimensions are 0.
    struct ItemIndices
    {
            std::uint64_t slice = 0;  /**< Is the index in the slowest dimension. */
            std::uint64_t row = 0;    /**< Is the index in the middle one. */
            std::uint64_t column = 0; /**< Is the index in the fastest one. */
    };
} // namespace SushiSYCL
