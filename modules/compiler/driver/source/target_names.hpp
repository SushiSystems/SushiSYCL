/**************************************************************************/
/* target_names.hpp                                                       */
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
 * @file target_names.hpp
 * @brief Declares how the names in a list of targets are told apart.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Returns the names a comma separates in @p list, without the empty ones.
    [[nodiscard]] inline std::vector<std::string> split_target_names(std::string_view list)
    {
        std::vector<std::string> names;
        while (!list.empty())
        {
            const std::string_view name = list.substr(0, list.find(','));
            if (!name.empty())
            {
                names.emplace_back(name);
            }
            list.remove_prefix(std::min(name.size() + 1, list.size()));
        }
        return names;
    }
} // namespace SushiSYCL::Compiler
