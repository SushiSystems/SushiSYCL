/**************************************************************************/
/* nvptx_generic_name.hpp                                                 */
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
 * @file nvptx_generic_name.hpp
 * @brief Splits the name of a target whose code the driver of an NVIDIA GPU finishes.
 * @author Mustafa Garip
 * @see docs/design/COMPILATION/PORTABLE_CODE.md
 */

#pragma once

#include <cstddef>

namespace SushiSYCL::TargetNvptx
{
    /// @brief Ends the name of a target that is compiled to PTX alone.
    inline constexpr char K_GENERIC_SUFFIX[] = "-generic";

    /// @brief Returns how many of the @p size characters at @p text name the architecture: all of
    /// them, or those before the generic suffix.
    [[nodiscard]] constexpr std::size_t architecture_name_size(const char* text,
                                                               std::size_t size) noexcept
    {
        constexpr std::size_t K_SUFFIX_SIZE = sizeof(K_GENERIC_SUFFIX) - 1;
        if (size < K_SUFFIX_SIZE)
        {
            return size;
        }
        const std::size_t rest = size - K_SUFFIX_SIZE;
        for (std::size_t index = 0; index < K_SUFFIX_SIZE; ++index)
        {
            if (text[rest + index] != K_GENERIC_SUFFIX[index])
            {
                return size;
            }
        }
        return rest;
    }
} // namespace SushiSYCL::TargetNvptx
