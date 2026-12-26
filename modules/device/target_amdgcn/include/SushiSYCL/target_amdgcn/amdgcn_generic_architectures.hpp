/**************************************************************************/
/* amdgcn_generic_architectures.hpp                                       */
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
 * @file amdgcn_generic_architectures.hpp
 * @brief Lists the generic AMD architectures and the GPUs their code objects run on.
 * @author Mustafa Garip
 * @see docs/design/COMPILATION/PORTABLE_CODE.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/architecture_number.hpp>

namespace SushiSYCL::TargetAmdgcn
{
    /// @brief Holds a generic architecture and one unbroken run of the GPUs it serves.
    struct GenericArchitecture
    {
            const char* name;     /**< Is the name AMD's compiler takes. */
            std::uint64_t oldest; /**< Is the number of the first GPU of the run. */
            std::uint64_t newest; /**< Is the number of the last GPU of the run. */
    };

    /// @brief Returns the run of @p name from stepping @p first to stepping @p last.
    [[nodiscard]] constexpr GenericArchitecture generic_run(const char* name, std::uint64_t major,
                                                            std::uint64_t minor,
                                                            std::uint64_t first,
                                                            std::uint64_t last) noexcept
    {
        return {name, architecture_number(ArchitectureFamily::Amd, major, minor, first),
                architecture_number(ArchitectureFamily::Amd, major, minor, last)};
    }

    /// @brief Lists every run; a family with a gap in its numbers has one entry per run.
    inline constexpr GenericArchitecture K_GENERIC_ARCHITECTURES[] = {
        generic_run("gfx10-1-generic", 10, 1, 0, 3), generic_run("gfx10-3-generic", 10, 3, 0, 6),
        generic_run("gfx11-generic", 11, 0, 0, 3),   generic_run("gfx11-generic", 11, 5, 0, 4),
        generic_run("gfx12-generic", 12, 0, 0, 1),
    };

    /// @brief Says whether the @p size characters at @p text are the whole of @p name.
    [[nodiscard]] constexpr bool is_whole_name(const char* text, std::size_t size,
                                               const char* name) noexcept
    {
        for (std::size_t index = 0; index < size; ++index)
        {
            if (name[index] == '\0' || name[index] != text[index])
            {
                return false;
            }
        }
        return name[size] == '\0';
    }

    /// @brief Says whether the @p size characters at @p text name a generic architecture.
    [[nodiscard]] constexpr bool is_generic_architecture(const char* text,
                                                         std::size_t size) noexcept
    {
        for (const GenericArchitecture& generic : K_GENERIC_ARCHITECTURES)
        {
            if (is_whole_name(text, size, generic.name))
            {
                return true;
            }
        }
        return false;
    }

    /// @brief Says whether code for the generic architecture the @p size characters at @p text name
    /// runs on the GPU numbered @p architecture.
    [[nodiscard]] constexpr bool generic_architecture_serves(const char* text, std::size_t size,
                                                             std::uint64_t architecture) noexcept
    {
        for (const GenericArchitecture& generic : K_GENERIC_ARCHITECTURES)
        {
            if (architecture >= generic.oldest && architecture <= generic.newest &&
                is_whole_name(text, size, generic.name))
            {
                return true;
            }
        }
        return false;
    }
} // namespace SushiSYCL::TargetAmdgcn
