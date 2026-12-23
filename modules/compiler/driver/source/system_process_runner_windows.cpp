/**************************************************************************/
/* system_process_runner_windows.cpp                                      */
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
 * @file system_process_runner_windows.cpp
 * @brief Defines the process runner over CreateProcessW.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_process_runner.hpp>

#if defined(_WIN32)

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <system_error>
#include <utility>

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <SushiSYCL/driver/response_file.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief The longest line CreateProcessW takes, its closing null character included.
        constexpr std::size_t K_LONGEST_LINE = 32767;

        /// @brief Returns UTF-8 @p text as UTF-16.
        std::wstring to_wide(std::string_view text)
        {
            const int length = static_cast<int>(text.size());
            const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0);
            std::wstring wide(static_cast<std::size_t>(size), L'\0');
            MultiByteToWideChar(CP_UTF8, 0, text.data(), length, wide.data(), size);
            return wide;
        }

        /// @brief Returns what the last failed call of this thread reports.
        std::string last_error()
        {
            return std::system_category().message(static_cast<int>(GetLastError()));
        }

        /// @brief Appends @p word so that the started program reads it back as it is.
        void append_word(std::wstring& line, std::wstring_view word)
        {
            line += line.empty() ? L"" : L" ";
            if (!word.empty() && word.find_first_of(L" \t\n\v\"") == std::wstring_view::npos)
            {
                line += word;
                return;
            }
            line += L'"';
            std::size_t backslashes = 0;
            for (const wchar_t character : word)
            {
                // Backslashes are doubled only where a quote follows them.
                if (character == L'"')
                {
                    line.append(backslashes + 1, L'\\');
                }
                backslashes = character == L'\\' ? backslashes + 1 : 0;
                line += character;
            }
            line.append(backslashes, L'\\');
            line += L'"';
        }

        /// @brief Returns the line that starts @p program with @p arguments.
        std::wstring command_line(const std::string& program,
                                  const std::vector<std::string>& arguments)
        {
            std::wstring line;
            append_word(line, to_wide(program));
            for (const std::string& argument : arguments)
            {
                append_word(line, to_wide(argument));
            }
            return line;
        }

        /// @brief Holds a file of its own in the temporary folder and deletes it at the end.
        class TemporaryFile final
        {
            public:
                /// @brief Creates the file with @p text in it.
                explicit TemporaryFile(const std::string& text)
                {
                    std::array<wchar_t, MAX_PATH + 1> folder{};
                    std::array<wchar_t, MAX_PATH + 1> name{};
                    if (GetTempPathW(static_cast<DWORD>(folder.size()), folder.data()) == 0 ||
                        GetTempFileNameW(folder.data(), L"syc", 0, name.data()) == 0)
                    {
                        return;
                    }
                    path_ = name.data();
                    std::ofstream file(std::filesystem::path(path_), std::ios::binary);
                    file << text;
                    file.close();
                    written_ = !file.fail();
                }

                TemporaryFile(const TemporaryFile&) = delete;
                TemporaryFile& operator=(const TemporaryFile&) = delete;
                TemporaryFile(TemporaryFile&&) = delete;
                TemporaryFile& operator=(TemporaryFile&&) = delete;

                ~TemporaryFile()
                {
                    if (!path_.empty())
                    {
                        DeleteFileW(path_.c_str());
                    }
                }

                /// @brief Returns whether the file holds its text.
                [[nodiscard]] bool is_written() const noexcept
                {
                    return written_;
                }

                /// @brief Returns the path of the file in UTF-8.
                [[nodiscard]] std::string path() const
                {
                    const std::u8string text = std::filesystem::path(path_).u8string();
                    return {text.begin(), text.end()};
                }

            private:
                std::wstring path_;    /**< Empty when no file was created. */
                bool written_ = false; /**< Says whether the text is in the file. */
        };

        /// @brief Starts @p line, waits for its program and returns the outcome.
        ProcessOutcome run_line(std::wstring line)
        {
            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
            startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
            startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
            PROCESS_INFORMATION process{};
            if (CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr,
                               &startup, &process) == 0)
            {
                return {0, last_error()};
            }
            CloseHandle(process.hThread);

            ProcessOutcome outcome;
            DWORD exit_code = 0;
            if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_FAILED ||
                GetExitCodeProcess(process.hProcess, &exit_code) == 0)
            {
                outcome.problem = last_error();
            }
            outcome.exit_code = static_cast<int>(exit_code);
            CloseHandle(process.hProcess);
            return outcome;
        }
    } // namespace

    ProcessOutcome SystemProcessRunner::run(const Command& command)
    {
        std::wstring line = command_line(command.program, command.arguments);
        if (line.size() < K_LONGEST_LINE)
        {
            return run_line(std::move(line));
        }
        if (!command.reads_response_files)
        {
            return {0, "its command line is longer than Windows allows"};
        }
        const TemporaryFile file(response_file_text(command.arguments));
        if (!file.is_written())
        {
            return {0, "its command line needs a response file and the temporary folder took none"};
        }
        return run_line(command_line(command.program, {"@" + file.path()}));
    }
} // namespace SushiSYCL::Compiler

#endif
