/**************************************************************************/
/* ptx_entries.cpp                                                        */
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
 * @file ptx_entries.cpp
 * @brief Implements the search for kernels in PTX.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#include "ptx_entries.hpp"

#include <cstddef>

namespace SushiSYCL::Compiler
{
    std::vector<std::string> ptx_entries(std::string_view ptx)
    {
        constexpr std::string_view K_ENTRY = ".entry ";
        std::vector<std::string> names;
        while (!ptx.empty())
        {
            const std::size_t end = ptx.find('\n');
            std::string_view line = ptx.substr(0, end);
            ptx.remove_prefix(end == std::string_view::npos ? ptx.size() : end + 1);
            // LLVM writes an entry's linkage and name on a line that starts with a directive.
            const std::size_t entry = line.find(K_ENTRY);
            if (!line.starts_with('.') || entry == std::string_view::npos)
            {
                continue;
            }
            line.remove_prefix(entry + K_ENTRY.size());
            names.emplace_back(line.substr(0, line.find_first_of("( \t\r")));
        }
        return names;
    }
} // namespace SushiSYCL::Compiler
