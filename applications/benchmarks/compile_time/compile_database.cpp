/**************************************************************************/
/* compile_database.cpp                                                   */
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
 * @file compile_database.cpp
 * @brief Implements the reader of a compile database.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "compile_database.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <utility>

namespace CompileTimeBenchmark
{
    namespace
    {
        /// @brief Pairs a key of an entry with the field that holds its value.
        struct Field
        {
                std::string_view key;              /**< Is the key in the file. */
                std::string CompileEntry::* value; /**< Is where its value goes. */
        };

        constexpr std::array K_FIELDS{
            Field{"directory", &CompileEntry::directory},
            Field{"command", &CompileEntry::command},
            Field{"file", &CompileEntry::file},
        };

        /// @brief Pairs the letter after a backslash with the character the two stand for.
        constexpr std::array K_ESCAPES{
            std::pair{'"', '"'},  std::pair{'\\', '\\'}, std::pair{'/', '/'},  std::pair{'n', '\n'},
            std::pair{'t', '\t'}, std::pair{'r', '\r'},  std::pair{'b', '\b'}, std::pair{'f', '\f'},
        };

        /// @brief Walks over the text of a database.
        class Reader final
        {
            public:
                /// @brief Starts at the beginning of @p text.
                explicit Reader(std::string_view text) noexcept : text_(text)
                {

                }

                /// @brief Passes @p mark after any white space.
                /// @return False, without a step, when something else is there.
                bool pass(char mark) noexcept
                {
                    place_ = std::min(text_.find_first_not_of(" \t\r\n", place_), text_.size());
                    if (place_ == text_.size() || text_[place_] != mark)
                    {
                        return false;
                    }
                    ++place_;
                    return true;
                }

                /// @brief Reads a string, or nothing where none is or it holds an unknown escape.
                std::optional<std::string> string()
                {
                    if (!pass('"'))
                    {
                        return std::nullopt;
                    }
                    std::string value;
                    while (place_ < text_.size() && text_[place_] != '"')
                    {
                        if (text_[place_] == '\\')
                        {
                            const auto escape =
                                place_ + 1 == text_.size()
                                    ? K_ESCAPES.end()
                                    : std::ranges::find(K_ESCAPES, text_[place_ + 1],
                                                        &std::pair<char, char>::first);
                            if (escape == K_ESCAPES.end())
                            {
                                return std::nullopt;
                            }
                            value += escape->second;
                            ++place_;
                        }
                        else
                        {
                            value += text_[place_];
                        }
                        ++place_;
                    }
                    return pass('"') ? std::optional(std::move(value)) : std::nullopt;
                }

                /// @brief Returns the number of the line the reader is in, from one on.
                [[nodiscard]] std::size_t line() const noexcept
                {
                    return 1 + static_cast<std::size_t>(
                                   std::ranges::count(text_.substr(0, place_), '\n'));
                }

            private:
                std::string_view text_; /**< Is the whole text. */
                std::size_t place_ = 0; /**< Is the place of the next character. */
        };

        /// @brief Reads one entry, or nothing where the text holds something else.
        std::optional<CompileEntry> read_entry(Reader& reader)
        {
            if (!reader.pass('{'))
            {
                return std::nullopt;
            }
            CompileEntry entry;
            do
            {
                const std::optional<std::string> key = reader.string();
                std::optional<std::string> value =
                    key && reader.pass(':') ? reader.string() : std::nullopt;
                if (!value)
                {
                    return std::nullopt;
                }
                const auto field = std::ranges::find(K_FIELDS, *key, &Field::key);
                if (field != K_FIELDS.end())
                {
                    entry.*field->value = std::move(*value);
                }
            } while (reader.pass(','));
            return reader.pass('}') ? std::optional(std::move(entry)) : std::nullopt;
        }
    } // namespace

    CompileDatabase read_compile_database(std::string_view text)
    {
        CompileDatabase database;
        Reader reader(text);
        bool is_read = reader.pass('[');
        if (is_read && reader.pass(']'))
        {
            return database;
        }
        while (is_read)
        {
            std::optional<CompileEntry> entry = read_entry(reader);
            is_read = entry.has_value();
            if (is_read)
            {
                database.entries.push_back(std::move(*entry));
            }
            if (!is_read || !reader.pass(','))
            {
                break;
            }
        }
        if (!is_read || !reader.pass(']'))
        {
            database.entries.clear();
            database.problem = "line " + std::to_string(reader.line()) +
                               " holds something else than the entries CMake writes";
        }
        return database;
    }
} // namespace CompileTimeBenchmark
