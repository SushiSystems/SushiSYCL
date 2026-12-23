/**************************************************************************/
/* response_file.cpp                                                      */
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
 * @file response_file.cpp
 * @brief Defines the reading and the writing of response files, quoted as GNU tools quote them.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/response_file.hpp>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_QUOTING_OPTION = "--rsp-quoting=";
        constexpr std::string_view K_BYTE_ORDER_MARK = "\xEF\xBB\xBF";

        /// @brief Returns whether @p character separates two arguments.
        constexpr bool is_space(char character) noexcept
        {
            return character == ' ' || character == '\t' || character == '\r' || character == '\n';
        }

        /// @brief Reads the arguments out of the text of one response file.
        class ArgumentReader final
        {
            public:
                /// @brief Starts at the first character of @p text, which outlives the reader.
                explicit ArgumentReader(std::string_view text) noexcept : text_(text)
                {
                }

                /// @brief Returns every argument of the text.
                std::vector<std::string> read()
                {
                    std::vector<std::string> arguments;
                    while (skip_spaces())
                    {
                        arguments.push_back(read_argument());
                    }
                    return arguments;
                }

            private:
                /// @brief Moves to the next argument and returns whether there is one.
                bool skip_spaces() noexcept
                {
                    while (position_ < text_.size() && is_space(text_[position_]))
                    {
                        ++position_;
                    }
                    return position_ < text_.size();
                }

                /// @brief Returns the argument at the position and moves behind it.
                std::string read_argument()
                {
                    std::string argument;
                    while (position_ < text_.size() && !is_space(text_[position_]))
                    {
                        const char character = text_[position_];
                        if (character == '"' || character == '\'')
                        {
                            ++position_;
                            read_quoted(character, argument);
                        }
                        else
                        {
                            read_character(argument);
                        }
                    }
                    return argument;
                }

                /// @brief Appends the characters up to @p quote and moves behind it.
                void read_quoted(char quote, std::string& argument)
                {
                    while (position_ < text_.size() && text_[position_] != quote)
                    {
                        read_character(argument);
                    }
                    ++position_;
                }

                /// @brief Appends one character, without the backslash that escapes it.
                void read_character(std::string& argument)
                {
                    if (text_[position_] == '\\' && position_ + 1 < text_.size())
                    {
                        ++position_;
                    }
                    argument.push_back(text_[position_]);
                    ++position_;
                }

                std::string_view text_;    /**< The text of the file. */
                std::size_t position_ = 0; /**< The next character to read. */
        };

        /// @brief Returns whether the last quoting option of @p arguments asks for Windows quoting.
        bool asks_for_windows_quoting(const std::vector<std::string>& arguments)
        {
            const auto option = std::find_if(arguments.rbegin(), arguments.rend(),
                                             [](const std::string& argument)
                                             {
                                                 return argument.starts_with(K_QUOTING_OPTION);
                                             });
            return option != arguments.rend() &&
                   std::string_view(*option).substr(K_QUOTING_OPTION.size()) == "windows";
        }

        /// @brief Reads response files into one list of arguments, files inside files included.
        class ResponseFileExpander final
        {
            public:
                /// @brief Takes the reader, which outlives the expander.
                ResponseFileExpander(const FileReader& read_file, bool windows_quoting)
                    : read_file_(read_file), windows_quoting_(windows_quoting)
                {
                }

                ResponseFileExpander(const ResponseFileExpander&) = delete;
                ResponseFileExpander& operator=(const ResponseFileExpander&) = delete;
                ResponseFileExpander(ResponseFileExpander&&) = delete;
                ResponseFileExpander& operator=(ResponseFileExpander&&) = delete;
                ~ResponseFileExpander() = default;

                /// @brief Returns @p arguments expanded; the expander is used once.
                ExpandedArguments expand(const std::vector<std::string>& arguments)
                {
                    append(arguments);
                    return std::move(result_);
                }

            private:
                /// @brief Appends each argument, or what its file holds, until a file is refused.
                void append(const std::vector<std::string>& arguments)
                {
                    for (const std::string& argument : arguments)
                    {
                        if (!result_.problem.empty())
                        {
                            return;
                        }
                        const std::optional<std::string> text = argument.starts_with('@')
                                                                    ? read_file_(argument.substr(1))
                                                                    : std::nullopt;
                        if (text)
                        {
                            append_file(argument.substr(1), *text);
                        }
                        else
                        {
                            result_.arguments.push_back(argument);
                        }
                    }
                }

                /// @brief Appends the arguments @p text holds, or refuses the file at @p path.
                void append_file(const std::string& path, std::string_view text)
                {
                    if (windows_quoting_)
                    {
                        result_.problem =
                            "'" + path +
                            "' is quoted for Windows (--rsp-quoting=windows); quote it "
                            "as GNU tools do";
                        return;
                    }
                    if (std::ranges::contains(open_files_, path))
                    {
                        result_.problem = "the response file '" + path + "' includes itself";
                        return;
                    }
                    if (text.starts_with(K_BYTE_ORDER_MARK))
                    {
                        text.remove_prefix(K_BYTE_ORDER_MARK.size());
                    }
                    open_files_.push_back(path);
                    append(ArgumentReader(text).read());
                    open_files_.pop_back();
                }

                const FileReader& read_file_; /**< Reads a file by its name. */
                bool windows_quoting_;        /**< Says that the files are quoted for Windows. */
                std::vector<std::string> open_files_; /**< The files being read, outermost first. */
                ExpandedArguments result_;            /**< What was read so far. */
        };
    } // namespace

    ExpandedArguments expand_response_files(const std::vector<std::string>& arguments,
                                            const FileReader& read_file)
    {
        return ResponseFileExpander(read_file, asks_for_windows_quoting(arguments))
            .expand(arguments);
    }

    std::string response_file_text(const std::vector<std::string>& arguments)
    {
        std::string text;
        for (const std::string& argument : arguments)
        {
            text.push_back('"');
            for (const char character : argument)
            {
                if (character == '"' || character == '\\')
                {
                    text.push_back('\\');
                }
                text.push_back(character);
            }
            text += "\"\n";
        }
        return text;
    }
} // namespace SushiSYCL::Compiler
