/**************************************************************************/
/* vendor_versions.hpp                                                    */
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
 * @file vendor_versions.hpp
 * @brief Numbers the architectures of each vendor by the version the vendor gives them.
 * @author Mustafa Garip
 * @see modules/extension/architectures/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/target_contract/architecture_number.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Returns the number of the compute capability @p major.@p minor.
    [[nodiscard]] constexpr std::uint64_t nvidia_version(std::uint64_t major, std::uint64_t minor,
                                                         std::uint64_t variant = 0) noexcept
    {
        return architecture_number(ArchitectureFamily::Nvidia, major, minor, variant);
    }

    /// @brief Returns the number of a `gfx` version.
    [[nodiscard]] constexpr std::uint64_t amd_version(std::uint64_t major, std::uint64_t minor,
                                                      std::uint64_t stepping) noexcept
    {
        return architecture_number(ArchitectureFamily::Amd, major, minor, stepping);
    }

    /// @brief Returns the number of a version of Intel's graphics.
    [[nodiscard]] constexpr std::uint64_t intel_version(std::uint64_t major, std::uint64_t release,
                                                        std::uint64_t revision) noexcept
    {
        return architecture_number(ArchitectureFamily::Intel, major, release, revision);
    }

    /// @brief Returns the number of x86-64, or of the model @p model of it.
    [[nodiscard]] constexpr std::uint64_t x86_version(std::uint64_t model = 0) noexcept
    {
        return architecture_number(ArchitectureFamily::X86, 64, model);
    }
} // namespace SushiSYCL::Extension
