/**************************************************************************/
/* property_order.hpp                                                     */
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
 * @file property_order.hpp
 * @brief Declares the number that puts the properties of a list in an order.
 * @author Mustafa Garip
 * @see modules/extension/property_lists/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Extension
{
    /**
     * @brief Returns the place of the property @p name among all others.
     *
     * A list sorts its properties by it, so two lists of the same ones are one type. The number is
     * the 64-bit FNV-1a hash of the name, so a new property needs no table.
     */
    [[nodiscard]] constexpr std::uint64_t property_order(const char* name) noexcept
    {
        std::uint64_t hash = 0xCBF29CE484222325;
        for (; *name != '\0'; ++name)
        {
            hash = (hash ^ static_cast<unsigned char>(*name)) * 0x100000001B3;
        }
        return hash;
    }
} // namespace SushiSYCL::Extension
