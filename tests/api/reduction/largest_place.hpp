/**************************************************************************/
/* largest_place.hpp                                                      */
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
 * @file largest_place.hpp
 * @brief Declares a value and an operator whose identity nobody knows.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#pragma once

#include <cstddef>

/// @brief Holds a number and where it was found.
struct LargestPlace
{
        int number;        /**< Holds the number. */
        std::size_t place; /**< Says where it is. */
};

/// @brief Keeps the larger number, and the earlier one of two equal ones.
struct KeepLargest
{
        /// @brief Returns @p earlier or @p later.
        constexpr LargestPlace operator()(const LargestPlace& earlier,
                                          const LargestPlace& later) const
        {
            return earlier.number < later.number ? later : earlier;
        }
};
