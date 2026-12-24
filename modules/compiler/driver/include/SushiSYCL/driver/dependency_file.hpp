/**************************************************************************/
/* dependency_file.hpp                                                    */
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
 * @file dependency_file.hpp
 * @brief Declares how the dependencies of several passes become one list.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Compiler
{
    /**
     * @brief Adds the files @p device_texts name to the rule in @p host_text.
     *
     * All texts are in Make's form, as clang writes them. A file is listed once, and one whose path
     * holds @p left_out is not listed.
     *
     * @return The host's text with its first rule replaced.
     */
    [[nodiscard]] std::string merge_dependencies(std::string_view host_text,
                                                 const std::vector<std::string>& device_texts,
                                                 std::string_view left_out);
} // namespace SushiSYCL::Compiler
