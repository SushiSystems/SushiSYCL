/**************************************************************************/
/* amdgcn_architecture.cpp                                                */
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
 * @file amdgcn_architecture.cpp
 * @brief Implements the names of AMD architectures.
 * @author Mustafa Garip
 * @see modules/compiler/amdgcn_target/README.md
 */

#include "amdgcn_architecture.hpp"

#include <algorithm>
#include <cstddef>

#include <SushiSYCL/target_amdgcn/amdgcn_generic_architectures.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_VENDOR = "amd_gpu_";

        /// @brief Returns the hexadecimal digit a name of AMD's spells @p version with.
        char digit_of(std::uint64_t version) noexcept
        {
            constexpr std::string_view K_DIGITS = "0123456789abcdef";
            return K_DIGITS[version % K_DIGITS.size()];
        }
    } // namespace

    std::string_view amdgcn_architecture(std::string_view target_name) noexcept
    {
        constexpr std::string_view K_FAMILY = "gfx1";
        constexpr std::size_t K_LENGTH = 7;
        if (!target_name.starts_with(K_VENDOR))
        {
            return {};
        }
        const std::string_view architecture = target_name.substr(K_VENDOR.size());
        if (TargetAmdgcn::is_generic_architecture(architecture.data(), architecture.size()))
        {
            return architecture;
        }
        // GPUs before gfx10 have waves of 64 alone; their numbers have three digits.
        const bool is_known = architecture.starts_with(K_FAMILY) &&
                              architecture.size() == K_LENGTH &&
                              std::ranges::all_of(architecture.substr(K_FAMILY.size()),
                                                  [](char digit)
                                                  {
                                                      return digit >= '0' && digit <= '9';
                                                  });
        return is_known ? architecture : std::string_view{};
    }

    std::string amdgcn_target_for(std::uint64_t gpu)
    {
        if (architecture_family(gpu) != ArchitectureFamily::Amd)
        {
            return {};
        }
        std::string name = std::string(K_VENDOR) + "gfx" + std::to_string(architecture_major(gpu));
        name += digit_of(architecture_minor(gpu));
        name += digit_of(architecture_revision(gpu));
        return amdgcn_architecture(name).empty() ? std::string{} : name;
    }

    std::vector<std::string> generic_amdgcn_targets()
    {
        std::vector<std::string> names;
        for (const TargetAmdgcn::GenericArchitecture& generic :
             TargetAmdgcn::K_GENERIC_ARCHITECTURES)
        {
            const std::string name = std::string(K_VENDOR) + generic.name;
            if (!std::ranges::contains(names, name))
            {
                names.push_back(name);
            }
        }
        return names;
    }
} // namespace SushiSYCL::Compiler
