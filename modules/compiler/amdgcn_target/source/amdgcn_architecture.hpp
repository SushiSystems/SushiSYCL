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
 * @brief Declares which AMD architectures a line can name.
 * @author Mustafa Garip
 * @see modules/compiler/amdgcn_target/README.md
 */

#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Compiler
{
    /**
     * @brief Returns the architecture @p target_name names, such as `gfx1036` or
     *        `gfx10-3-generic`.
     * @return An empty text for a name that is no `amd_gpu_` architecture with waves of 32.
     */
    [[nodiscard]] std::string_view amdgcn_architecture(std::string_view target_name) noexcept;

    /// @brief Returns the name of the target for the GPU numbered @p gpu, or an empty one for a GPU
    /// without waves of 32 or of another vendor.
    [[nodiscard]] std::string amdgcn_target_for(std::uint64_t gpu);

    /// @brief Returns the name of the target of every generic architecture, each once.
    [[nodiscard]] std::vector<std::string> generic_amdgcn_targets();
} // namespace SushiSYCL::Compiler
