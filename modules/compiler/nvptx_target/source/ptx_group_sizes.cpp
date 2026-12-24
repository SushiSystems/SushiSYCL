/**************************************************************************/
/* ptx_group_sizes.cpp                                                    */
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
 * @file ptx_group_sizes.cpp
 * @brief Reads the entries of PTX line by line and copies what stands between the new directives.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#include "ptx_group_sizes.hpp"

#include <cstddef>

namespace SushiSYCL::Compiler
{
    std::optional<std::string> with_group_sizes(std::string_view ptx)
    {
        constexpr std::string_view K_NOTE = "// sushisycl.required_group_size ";
        if (!ptx.contains(K_NOTE))
        {
            return std::nullopt;
        }
        std::string text;
        std::size_t copied = 0;
        std::size_t position = 0;
        bool is_in_entry = false;
        // It is the line of the brace that opens the entry's body, until a size is written there.
        std::optional<std::size_t> body;
        while (position < ptx.size())
        {
            const std::size_t end = ptx.find('\n', position);
            const std::size_t next = end == std::string_view::npos ? ptx.size() : end + 1;
            const std::string_view line = ptx.substr(position, end - position);
            if (line.starts_with('.'))
            {
                is_in_entry = line.contains(".entry ");
                body.reset();
            }
            else if (is_in_entry && line.starts_with('{'))
            {
                body = position;
            }
            else if (const std::size_t note = line.find(K_NOTE);
                     body && note != std::string_view::npos)
            {
                text += ptx.substr(copied, *body - copied);
                text += ".reqntid ";
                for (const char letter : line.substr(note + K_NOTE.size()))
                {
                    if (letter == ' ')
                    {
                        text += ", ";
                    }
                    else if (letter != '\r')
                    {
                        text += letter;
                    }
                }
                text += '\n';
                copied = *body;
                body.reset();
            }
            position = next;
        }
        text += ptx.substr(copied);
        return text;
    }
} // namespace SushiSYCL::Compiler
