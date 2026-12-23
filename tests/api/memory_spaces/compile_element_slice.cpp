/**************************************************************************/
/* compile_element_slice.cpp                                              */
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
 * @file compile_element_slice.cpp
 * @brief Checks the elements a subscript reaches one index at a time.
 * @author Mustafa Garip
 * @see tests/api/memory_spaces/README.md
 */

#include <SushiSYCL/memory_spaces/element_slice.hpp>

#include <cstddef>

namespace ElementSliceChecks
{
    /// @brief Returns the number of the element at the three indices of a 2 x 3 x 4 block.
    constexpr int number_at(std::size_t slice, std::size_t row, std::size_t column)
    {
        int numbers[24] = {};
        for (int index = 0; index < 24; ++index)
        {
            numbers[index] = index;
        }
        const std::size_t counts[3] = {2, 3, 4};
        return SushiSYCL::Api::ElementSlice<int, 3>(numbers, counts)[slice][row][column];
    }
} // namespace ElementSliceChecks

static_assert(ElementSliceChecks::number_at(0, 0, 0) == 0);
static_assert(ElementSliceChecks::number_at(1, 2, 3) == 23);
static_assert(ElementSliceChecks::number_at(1, 0, 2) == 14);
