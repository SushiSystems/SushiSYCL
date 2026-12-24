/**************************************************************************/
/* spirv_group_sizes.hpp                                                  */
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
 * @file spirv_group_sizes.hpp
 * @brief Declares with_group_sizes, which turns the group sizes kernels name into execution modes.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    class SpirvInstructions;

    /**
     * @brief Returns @p module with an execution mode for each size its kernels fix.
     *
     * A kernel names a size by a call of a function of `spirv_sizes.hpp`, in the module
     * `target_spirv`; the calls are left out.
     * @return Nothing when no kernel fixes one.
     */
    [[nodiscard]] std::optional<std::string>
    with_group_sizes(std::string_view module, const SpirvInstructions& instructions);
} // namespace SushiSYCL::Compiler
