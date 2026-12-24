/**************************************************************************/
/* front_end_jobs.cpp                                                     */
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
 * @file front_end_jobs.cpp
 * @brief Implements the reader of clang's `-###` output.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/front_end_jobs.hpp>

#include <cstddef>
#include <utility>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the quoted words of @p line without their quotes and escapes.
        std::vector<std::string> quoted_words(std::string_view line)
        {
            std::vector<std::string> words;
            std::size_t position = line.find('"');
            while (position != std::string_view::npos)
            {
                std::string word;
                ++position;
                while (position < line.size() && line[position] != '"')
                {
                    // clang escapes quotes, backslashes and dollar signs with a backslash.
                    if (line[position] == '\\' && position + 1 < line.size())
                    {
                        ++position;
                    }
                    word += line[position];
                    ++position;
                }
                words.push_back(std::move(word));
                position = line.find('"', position + 1);
            }
            return words;
        }
    } // namespace

    std::vector<std::vector<std::string>> front_end_jobs(std::string_view printed)
    {
        std::vector<std::vector<std::string>> jobs;
        while (!printed.empty())
        {
            const std::size_t end = printed.find('\n');
            const std::string_view line = printed.substr(0, end);
            printed.remove_prefix(end == std::string_view::npos ? printed.size() : end + 1);
            // A job is printed as ` "program" "argument"...`; other lines start with a letter.
            if (!line.starts_with(" \""))
            {
                continue;
            }
            std::vector<std::string> words = quoted_words(line);
            if (words.size() > 2 && words[1] == "-cc1")
            {
                words.erase(words.begin(), words.begin() + 2);
                jobs.push_back(std::move(words));
            }
        }
        return jobs;
    }
} // namespace SushiSYCL::Compiler
