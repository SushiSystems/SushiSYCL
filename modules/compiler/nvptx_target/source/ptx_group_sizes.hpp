/**************************************************************************/
/* ptx_group_sizes.hpp                                                    */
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
 * @file ptx_group_sizes.hpp
 * @brief Declares with_group_sizes, which turns the group sizes in PTX comments into directives.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    /**
     * @brief Returns @p ptx with `.reqntid` at each entry whose body names a required group size.
     *
     * `NvptxSizes` of the module `target_nvptx` writes the comment.
     * @return Nothing when no entry names one.
     */
    [[nodiscard]] std::optional<std::string> with_group_sizes(std::string_view ptx);
} // namespace SushiSYCL::Compiler
