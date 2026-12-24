/**************************************************************************/
/* dependency_file.cpp                                                    */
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
 * @file dependency_file.cpp
 * @brief Implements the merge of dependency files.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/dependency_file.hpp>

#include <algorithm>
#include <cstddef>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Holds the rules of a dependency file; a path keeps Make's escapes.
        struct DependencyRules
        {
                std::string target;             /**< What the first rule is for. */
                std::vector<std::string> files; /**< The files of the first rule, in order. */
                bool has_empty_rules = false;   /**< Says whether each file has an empty rule. */
        };

        /// @brief Returns the length of the escape or line break at @p position, 0 for neither.
        std::size_t break_length(std::string_view text, std::size_t position)
        {
            if (text.substr(position).starts_with("\\\r\n"))
            {
                return 3;
            }
            return text.substr(position).starts_with("\\\n") ? 2 : 0;
        }

        /// @brief Returns the words of @p rule, a rule on one or more joined lines.
        std::vector<std::string> words_of(std::string_view rule)
        {
            std::vector<std::string> words;
            std::string word;
            const auto finish_word = [&]
            {
                if (!word.empty())
                {
                    words.push_back(std::move(word));
                    word.clear();
                }
            };
            for (std::size_t position = 0; position < rule.size(); ++position)
            {
                if (const std::size_t length = break_length(rule, position); length != 0)
                {
                    finish_word();
                    position += length - 1;
                }
                else if (rule.substr(position).starts_with("\\ "))
                {
                    word += "\\ ";
                    ++position;
                }
                else if (rule[position] == ' ' || rule[position] == '\t' || rule[position] == '\r')
                {
                    finish_word();
                }
                else
                {
                    word += rule[position];
                }
            }
            finish_word();
            return words;
        }

        /// @brief Returns where the first line that is not continued ends.
        std::size_t rule_end(std::string_view text)
        {
            std::size_t end = text.find('\n');
            while (end != std::string_view::npos &&
                   (text.substr(0, end).ends_with('\\') || text.substr(0, end).ends_with("\\\r")))
            {
                end = text.find('\n', end + 1);
            }
            return end == std::string_view::npos ? text.size() : end;
        }

        /// @brief Reads the first rule of @p text.
        DependencyRules read_rules(std::string_view text)
        {
            DependencyRules rules;
            const std::size_t end = rule_end(text);
            std::vector<std::string> words = words_of(text.substr(0, end));
            const auto colon = std::ranges::find_if(words,
                                                    [](const std::string& word)
                                                    {
                                                        return word.ends_with(':');
                                                    });
            if (colon == words.end())
            {
                return rules;
            }
            for (auto word = words.begin(); word <= colon; ++word)
            {
                rules.target += (rules.target.empty() ? "" : " ") + *word;
            }
            rules.files.assign(colon + 1, words.end());
            rules.has_empty_rules = text.find(':', end) != std::string_view::npos;
            return rules;
        }
    } // namespace

    std::string merge_dependencies(std::string_view host_text,
                                   const std::vector<std::string>& device_texts,
                                   std::string_view left_out)
    {
        const DependencyRules host = read_rules(host_text);
        std::vector<std::string> files;
        const auto add = [&](const std::vector<std::string>& more)
        {
            for (const std::string& file : more)
            {
                if (!file.contains(left_out) && !std::ranges::contains(files, file))
                {
                    files.push_back(file);
                }
            }
        };
        add(host.files);
        for (const std::string& text : device_texts)
        {
            add(read_rules(text).files);
        }

        std::string merged = host.target;
        for (const std::string& file : files)
        {
            merged += " \\\n  " + file;
        }
        merged += '\n';
        // The first file is the source, which clang gives no rule of its own.
        for (std::size_t index = 1; host.has_empty_rules && index < files.size(); ++index)
        {
            merged += files[index] + ":\n";
        }
        return merged;
    }
} // namespace SushiSYCL::Compiler
