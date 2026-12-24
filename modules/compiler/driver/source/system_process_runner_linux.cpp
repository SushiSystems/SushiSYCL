/**************************************************************************/
/* system_process_runner_linux.cpp                                        */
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
 * @file system_process_runner_linux.cpp
 * @brief Defines the process runner over posix_spawn.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_process_runner.hpp>

#if defined(__linux__)

#include <array>
#include <cerrno>
#include <cstddef>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>
#include <utility>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Added to a signal's number in an exit code, as a shell does.
        constexpr int K_SIGNAL_EXIT_BASE = 128;

        /// @brief Returns the outcome of a program that could not be started or waited for.
        ProcessOutcome failure(int error)
        {
            return {0, std::system_category().message(error)};
        }

        /// @brief Holds the two ends of a pipe and closes them at the end.
        class Pipe final
        {
            public:
                /// @brief Opens the pipe; a started program inherits neither end by itself.
                Pipe() noexcept : error_(pipe2(ends_.data(), O_CLOEXEC) == 0 ? 0 : errno)
                {
                }

                Pipe(const Pipe&) = delete;
                Pipe& operator=(const Pipe&) = delete;
                Pipe(Pipe&&) = delete;
                Pipe& operator=(Pipe&&) = delete;

                ~Pipe()
                {
                    close_end(0);
                    close_end(1);
                }

                /// @brief Returns the error of opening it, 0 for none.
                [[nodiscard]] int error() const noexcept
                {
                    return error_;
                }

                /// @brief Returns the end a program writes to.
                [[nodiscard]] int writer() const noexcept
                {
                    return ends_[1];
                }

                /// @brief Closes this process's writing end and returns everything the other wrote.
                [[nodiscard]] std::string read_to_end()
                {
                    close_end(1);
                    std::string text;
                    std::array<char, 4096> block{};
                    ssize_t count = 0;
                    while ((count = read(ends_[0], block.data(), block.size())) > 0 ||
                           (count < 0 && errno == EINTR))
                    {
                        text.append(block.data(), count > 0 ? static_cast<std::size_t>(count) : 0);
                    }
                    return text;
                }

            private:
                /// @brief Closes one end if it is open.
                void close_end(std::size_t end) noexcept
                {
                    if (ends_[end] >= 0)
                    {
                        close(ends_[end]);
                        ends_[end] = -1;
                    }
                }

                std::array<int, 2> ends_{-1, -1}; /**< The reading end, then the writing one. */
                int error_;                       /**< What opening the pipe failed with. */
        };

        /// @brief Starts @p command with @p actions and returns 0 or an error.
        int start(const Command& command, const posix_spawn_file_actions_t* actions, pid_t& process)
        {
            // posix_spawnp takes pointers to characters it does not write.
            std::vector<char*> words;
            words.reserve(command.arguments.size() + 2);
            words.push_back(const_cast<char*>(command.program.c_str()));
            for (const std::string& argument : command.arguments)
            {
                words.push_back(const_cast<char*>(argument.c_str()));
            }
            words.push_back(nullptr);
            return posix_spawnp(&process, words.front(), actions, nullptr, words.data(), environ);
        }

        /// @brief Waits for @p process and returns what became of it.
        ProcessOutcome wait_for(pid_t process)
        {
            int status = 0;
            while (waitpid(process, &status, 0) < 0)
            {
                if (errno != EINTR)
                {
                    return failure(errno);
                }
            }
            return {WIFSIGNALED(status) ? K_SIGNAL_EXIT_BASE + WTERMSIG(status)
                                        : WEXITSTATUS(status),
                    {}};
        }
    } // namespace

    ProcessOutcome SystemProcessRunner::run(const Command& command)
    {
        pid_t process = 0;
        const int error = start(command, nullptr, process);
        return error != 0 ? failure(error) : wait_for(process);
    }

    CapturedRun SystemProcessRunner::capture(const Command& command)
    {
        Pipe errors;
        if (errors.error() != 0)
        {
            return {failure(errors.error()), {}};
        }
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_adddup2(&actions, errors.writer(), STDERR_FILENO);
        pid_t process = 0;
        const int error = start(command, &actions, process);
        posix_spawn_file_actions_destroy(&actions);
        if (error != 0)
        {
            return {failure(error), {}};
        }
        std::string text = errors.read_to_end();
        return {wait_for(process), std::move(text)};
    }
} // namespace SushiSYCL::Compiler

#endif
