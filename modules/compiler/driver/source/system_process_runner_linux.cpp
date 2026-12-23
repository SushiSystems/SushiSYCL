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

#include <cerrno>
#include <spawn.h>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>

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
    } // namespace

    ProcessOutcome SystemProcessRunner::run(const Command& command)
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

        pid_t process = 0;
        const int error =
            posix_spawnp(&process, words.front(), nullptr, nullptr, words.data(), environ);
        if (error != 0)
        {
            return failure(error);
        }

        int status = 0;
        while (waitpid(process, &status, 0) < 0)
        {
            if (errno != EINTR)
            {
                return failure(errno);
            }
        }
        return {WIFSIGNALED(status) ? K_SIGNAL_EXIT_BASE + WTERMSIG(status) : WEXITSTATUS(status),
                {}};
    }
} // namespace SushiSYCL::Compiler

#endif
