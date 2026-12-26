/**************************************************************************/
/* amdgcn_architecture.hpp                                                */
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
 * @file amdgcn_architecture.hpp
 * @brief Reads the number of an AMD architecture from its name.
 * @author Mustafa Garip
 * @see modules/device/target_amdgcn/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/architecture_number.hpp>

namespace SushiSYCL::TargetAmdgcn
{
    /// @brief Returns the value of the hexadecimal digit @p digit, or 16 for another character.
    [[nodiscard]] constexpr std::uint64_t digit_value(char digit) noexcept
    {
        if (digit >= '0' && digit <= '9')
        {
            return static_cast<std::uint64_t>(digit - '0');
        }
        return digit >= 'a' && digit <= 'f' ? static_cast<std::uint64_t>(digit - 'a') + 10 : 16;
    }

    /**
     * @brief Returns the number of the generic architecture whose name after `gfx` is @p text,
     *        such as `10_3_generic`, or 0.
     *
     * It is the number of the oldest GPU of the family, so code asks it for what every member has.
     */
    [[nodiscard]] constexpr std::uint64_t generic_architecture_number(const char* text) noexcept
    {
        constexpr char K_ENDING[] = "_generic";
        std::uint64_t major = 0;
        while (digit_value(*text) < 10)
        {
            major = major * 10 + digit_value(*text++);
        }
        std::uint64_t minor = 0;
        if (text[0] == '_' && digit_value(text[1]) < 10)
        {
            minor = digit_value(text[1]);
            text += 2;
        }
        for (const char expected : K_ENDING)
        {
            if (*text++ != expected)
            {
                return 0;
            }
        }
        return major == 0 ? 0 : architecture_number(ArchitectureFamily::Amd, major, minor);
    }

    /**
     * @brief Returns the number of the architecture @p name names, such as `gfx1036`, or 0.
     *
     * The last digit is the stepping, the one before it the minor version, both hexadecimal; the
     * decimal digits before them are the major version. A generic name is spelled with underscores,
     * as clang's `__amdgcn_processor__` has it.
     */
    [[nodiscard]] constexpr std::uint64_t amdgcn_architecture(const char* name) noexcept
    {
        if (name[0] != 'g' || name[1] != 'f' || name[2] != 'x')
        {
            return 0;
        }
        const char* const digits = name + 3;
        std::size_t count = 0;
        while (digit_value(digits[count]) < 16)
        {
            ++count;
        }
        if (digits[count] == '_')
        {
            return generic_architecture_number(digits);
        }
        if (digits[count] != '\0' || count < 3)
        {
            return 0;
        }
        std::uint64_t major = 0;
        for (std::size_t position = 0; position < count - 2; ++position)
        {
            major = major * 10 + digit_value(digits[position]);
        }
        return architecture_number(ArchitectureFamily::Amd, major, digit_value(digits[count - 2]),
                                   digit_value(digits[count - 1]));
    }
} // namespace SushiSYCL::TargetAmdgcn
