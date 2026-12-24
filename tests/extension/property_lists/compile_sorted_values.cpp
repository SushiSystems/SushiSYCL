/**************************************************************************/
/* compile_sorted_values.cpp                                              */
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
 * @file compile_sorted_values.cpp
 * @brief Checks that property values are sorted by the numbers of their keys.
 * @author Mustafa Garip
 * @see tests/extension/property_lists/README.md
 */

#include <SushiSYCL/property_lists/sorted_values.hpp>

#include <cstdint>
#include <type_traits>

namespace
{
    using SushiSYCL::Extension::SortedValues;
    using SushiSYCL::Extension::SortValues;

    /// @brief Is a value whose key has the number @p Number.
    template <std::uint64_t Number>
    struct Numbered
    {
            struct key_t
            {
                    static constexpr std::uint64_t K_ORDER = Number;
            };
    };
} // namespace

static_assert(std::is_same_v<SortValues<>::Type, SortedValues<>>);
static_assert(std::is_same_v<SortValues<Numbered<3>, Numbered<1>, Numbered<4>, Numbered<2>>::Type,
                             SortedValues<Numbered<1>, Numbered<2>, Numbered<3>, Numbered<4>>>);
static_assert(std::is_same_v<SortValues<Numbered<1>, Numbered<2>>::Type,
                             SortValues<Numbered<2>, Numbered<1>>::Type>);
