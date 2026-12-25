/**************************************************************************/
/* command_words_windows.cpp                                              */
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
 * @file command_words_windows.cpp
 * @brief Implements the words of a command line by the rules of Windows programs.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "command_words.hpp"

#if defined(_WIN32)

#include <cstddef>

namespace CompileTimeBenchmark
{
    std::vector<std::string> split_command_line(std::string_view line)
    {
        std::vector<std::string> words;
        std::string word;
        bool is_open = false;
        bool is_quoted = false;
        for (std::size_t place = 0; place < line.size(); ++place)
        {
            if (!is_quoted && (line[place] == ' ' || line[place] == '\t'))
            {
                if (is_open)
                {
                    words.push_back(word);
                }
                word.clear();
                is_open = false;
                continue;
            }
            is_open = true;
            const std::size_t end = line.find_first_not_of('\\', place);
            const std::size_t after = end == std::string_view::npos ? line.size() : end;
            const std::size_t backslashes = after - place;
            // Backslashes escape one another only in front of a quote.
            if (after < line.size() && line[after] == '"')
            {
                word.append(backslashes / 2, '\\');
                if (backslashes % 2 == 1)
                {
                    word += '"';
                }
                else
                {
                    is_quoted = !is_quoted;
                }
                place = after;
                continue;
            }
            if (backslashes != 0)
            {
                word.append(backslashes, '\\');
                place = after - 1;
                continue;
            }
            word += line[place];
        }
        if (is_open)
        {
            words.push_back(word);
        }
        return words;
    }
} // namespace CompileTimeBenchmark

#endif
