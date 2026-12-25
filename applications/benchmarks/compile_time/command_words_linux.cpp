/**************************************************************************/
/* command_words_linux.cpp                                                */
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
 * @file command_words_linux.cpp
 * @brief Implements the words of a command line by the rules of the shell.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "command_words.hpp"

#if !defined(_WIN32)

namespace CompileTimeBenchmark
{
    std::vector<std::string> split_command_line(std::string_view line)
    {
        std::vector<std::string> words;
        std::string word;
        bool is_open = false;
        char quote = '\0';
        for (std::size_t place = 0; place < line.size(); ++place)
        {
            const char character = line[place];
            if (quote == '\0' && (character == ' ' || character == '\t'))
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
            if (character == quote || (quote == '\0' && (character == '"' || character == '\'')))
            {
                quote = quote == '\0' ? character : '\0';
                continue;
            }
            const bool is_escaped =
                character == '\\' && place + 1 < line.size() &&
                (quote == '\0' ||
                 (quote == '"' && (line[place + 1] == '"' || line[place + 1] == '\\')));
            place += is_escaped ? 1 : 0;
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
