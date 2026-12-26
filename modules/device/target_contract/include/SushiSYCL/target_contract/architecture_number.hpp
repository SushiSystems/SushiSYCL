/**************************************************************************/
/* architecture_number.hpp                                                */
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
 * @file architecture_number.hpp
 * @brief Numbers the architectures of devices, so that newer ones of a family have larger numbers.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

namespace SushiSYCL
{
    /// @brief Names who defines the versions of an architecture.
    enum class ArchitectureFamily : std::uint8_t
    {
        Unknown, /**< Is none of the others. */
        Nvidia,  /**< Counts compute capabilities. */
        Amd,     /**< Counts `gfx` versions. */
        Intel,   /**< Counts the versions of Intel's graphics. */
        X86,     /**< Is the x86 instruction set. */
    };

    /// @brief Returns the number of an architecture; within a family they order as versions do.
    [[nodiscard]] constexpr std::uint64_t architecture_number(ArchitectureFamily family,
                                                              std::uint64_t major,
                                                              std::uint64_t minor = 0,
                                                              std::uint64_t revision = 0) noexcept
    {
        return static_cast<std::uint64_t>(family) << 56 | major << 32 | minor << 16 | revision;
    }

    /// @brief Returns the family of the architecture @p number names.
    [[nodiscard]] constexpr ArchitectureFamily architecture_family(std::uint64_t number) noexcept
    {
        return static_cast<ArchitectureFamily>(number >> 56);
    }

    /// @brief Returns the major version of the architecture @p number names.
    [[nodiscard]] constexpr std::uint64_t architecture_major(std::uint64_t number) noexcept
    {
        return number >> 32 & 0xFFFFFF;
    }

    /// @brief Returns the minor version of the architecture @p number names.
    [[nodiscard]] constexpr std::uint64_t architecture_minor(std::uint64_t number) noexcept
    {
        return number >> 16 & 0xFFFF;
    }

    /// @brief Returns the revision of the architecture @p number names.
    [[nodiscard]] constexpr std::uint64_t architecture_revision(std::uint64_t number) noexcept
    {
        return number & 0xFFFF;
    }

    /// @brief Is the architecture @p Target compiles for, or 0 when the pass does not know it.
    template <typename Target, typename = void>
    inline constexpr std::uint64_t target_architecture_v = 0;

    /// @brief Reads the number of a target that states one.
    template <typename Target>
    inline constexpr std::uint64_t
        target_architecture_v<Target, std::void_t<decltype(Target::K_ARCHITECTURE)>> =
            Target::K_ARCHITECTURE;
} // namespace SushiSYCL
