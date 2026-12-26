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
#include <memory>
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

        /// @brief Closes a handle at the end.
        class OwnedHandle final
        {
            public:
                OwnedHandle() = default;

                OwnedHandle(const OwnedHandle&) = delete;
                OwnedHandle& operator=(const OwnedHandle&) = delete;
                OwnedHandle(OwnedHandle&&) = delete;
                OwnedHandle& operator=(OwnedHandle&&) = delete;

                ~OwnedHandle()
                {
                    close();
                }

                /// @brief Closes the handle now.
                void close() noexcept
                {
                    if (handle_ != nullptr)
                    {
                        CloseHandle(handle_);
                        handle_ = nullptr;
                    }
                }

                /// @brief Returns the handle, or null.
                [[nodiscard]] HANDLE get() const noexcept
                {
                    return handle_;
                }

                /// @brief Returns where a system call stores the handle.
                [[nodiscard]] HANDLE* address() noexcept
                {
                    return &handle_;
                }

            private:
                HANDLE handle_ = nullptr; /**< Is null when there is nothing to close. */
        };

        /// @brief Returns everything a program writes to the pipe @p reader reads.
        std::string read_to_end(HANDLE reader)
        {
            std::string text;
            std::array<char, 4096> block{};
            DWORD count = 0;
            while (ReadFile(reader, block.data(), static_cast<DWORD>(block.size()), &count,
                            nullptr) != 0 &&
                   count != 0)
            {
                text.append(block.data(), count);
            }
            return text;
        }

        /// @brief Starts @p line, whose program writes its errors to @p errors, and returns an empty
        /// text or why it did not start.
        std::string spawn(std::wstring line, HANDLE errors, OwnedHandle& process)
        {
            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
            startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
            startup.hStdError = errors;
            PROCESS_INFORMATION started{};
            if (CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr,
                               &startup, &started) == 0)
            {
                return last_error();
            }
            CloseHandle(started.hThread);
            *process.address() = started.hProcess;
            return {};
        }

        /// @brief Waits for @p process and returns what became of it.
        ProcessOutcome wait_for(const OwnedHandle& process)
        {
            ProcessOutcome outcome;
            DWORD exit_code = 0;
            if (WaitForSingleObject(process.get(), INFINITE) == WAIT_FAILED ||
                GetExitCodeProcess(process.get(), &exit_code) == 0)
            {
                outcome.problem = last_error();
            }
            outcome.exit_code = static_cast<int>(exit_code);
            return outcome;
        }

        /// @brief Runs @p line with this process's own standard error.
        ProcessOutcome run_line(std::wstring line)
        {
            OwnedHandle process;
            std::string problem = spawn(std::move(line), GetStdHandle(STD_ERROR_HANDLE), process);
            return problem.empty() ? wait_for(process) : ProcessOutcome{0, std::move(problem)};
        }

        /// @brief Runs @p line and reads its standard error.
        CapturedRun capture_line(std::wstring line)
        {
            OwnedHandle reader;
            OwnedHandle writer;
            if (CreatePipe(reader.address(), writer.address(), nullptr, 0) == 0 ||
                SetHandleInformation(writer.get(), HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) == 0)
            {
                return {{0, last_error()}, {}};
            }
            OwnedHandle process;
            std::string problem = spawn(std::move(line), writer.get(), process);
            if (!problem.empty())
            {
                return {{0, std::move(problem)}, {}};
            }
            // The pipe ends when the program holds its only writing end.
            writer.close();
            std::string errors = read_to_end(reader.get());
            return {wait_for(process), std::move(errors)};
        }

        /// @brief Holds the line that starts a command, and its response file while it runs.
        class StartLine final
        {
            public:
                /// @brief Writes the line, through a file when Windows takes none that long.
                explicit StartLine(const Command& command)
                    : text_(command_line(command.program, command.arguments))
                {
                    if (text_.size() < K_LONGEST_LINE)
                    {
                        return;
                    }
                    if (!command.reads_response_files)
                    {
                        problem_ = "its command line is longer than Windows allows";
                        return;
                    }
                    file_.emplace(response_file_text(command.arguments));
                    if (!file_->is_written())
                    {
                        problem_ = "its command line needs a response file and the temporary "
                                   "folder took none";
                        return;
                    }
                    text_ = command_line(command.program, {"@" + file_->path()});
                }

                /// @brief Returns the line.
                [[nodiscard]] const std::wstring& text() const noexcept
                {
                    return text_;
                }

                /// @brief Returns why there is no line, or an empty text.
                [[nodiscard]] const std::string& problem() const noexcept
                {
                    return problem_;
                }

            private:
                std::wstring text_;                 /**< The line. */
                std::optional<TemporaryFile> file_; /**< Holds the arguments of a long line. */
                std::string problem_;               /**< Is empty when the line can be started. */
        };

        /// @brief Creates the file at @p path as what a started program writes to.
        void create_inherited_file(const std::string& path, OwnedHandle& file)
        {
            SECURITY_ATTRIBUTES inherited{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
            const HANDLE created =
                CreateFileW(to_wide(path).c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherited,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            *file.address() = created == INVALID_HANDLE_VALUE ? nullptr : created;
        }

        /// @brief Holds a program that runs beside this one.
        class WindowsProgram final : public RunningProgram
        {
            public:
                /// @brief Writes the line of @p command.
                explicit WindowsProgram(const Command& command) : line_(command)
                {
                }

                WindowsProgram(const WindowsProgram&) = delete;
                WindowsProgram& operator=(const WindowsProgram&) = delete;
                WindowsProgram(WindowsProgram&&) = delete;
                WindowsProgram& operator=(WindowsProgram&&) = delete;

                ~WindowsProgram() override
                {
                    if (process_.get() != nullptr)
                    {
                        TerminateProcess(process_.get(), 1);
                        WaitForSingleObject(process_.get(), INFINITE);
                    }
                }

                /// @brief Starts the program with the file at @p errors_path as its standard error
                /// and returns an empty text or why it did not start.
                [[nodiscard]] std::string spawn_with(const std::string& errors_path)
                {
                    if (!line_.problem().empty())
                    {
                        return line_.problem();
                    }
                    OwnedHandle errors;
                    create_inherited_file(errors_path, errors);
                    return errors.get() == nullptr ? last_error()
                                                   : spawn(line_.text(), errors.get(), process_);
                }

                ProcessOutcome wait() override
                {
                    const ProcessOutcome outcome = wait_for(process_);
                    process_.close();
                    return outcome;
                }

            private:
                StartLine line_;      /**< Keeps the response file while the program runs. */
                OwnedHandle process_; /**< Is null when the program was waited for. */
        };
    } // namespace

    ProcessOutcome SystemProcessRunner::run(const Command& command)
    {
        const StartLine line(command);
        return line.problem().empty() ? run_line(line.text()) : ProcessOutcome{0, line.problem()};
    }

    CapturedRun SystemProcessRunner::capture(const Command& command)
    {
        const StartLine line(command);
        return line.problem().empty() ? capture_line(line.text())
                                      : CapturedRun{{0, line.problem()}, {}};
    }

    StartedRun SystemProcessRunner::start(const Command& command, const std::string& errors_path)
    {
        auto program = std::make_unique<WindowsProgram>(command);
        std::string problem = program->spawn_with(errors_path);
        return problem.empty() ? StartedRun{std::move(program), {}}
                               : StartedRun{nullptr, std::move(problem)};
    }
} // namespace SushiSYCL::Compiler

#endif
