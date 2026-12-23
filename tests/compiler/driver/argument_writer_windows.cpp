/**************************************************************************/
/* argument_writer_windows.cpp                                            */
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
 * @file argument_writer_windows.cpp
 * @brief Hands the arguments of a Windows program to write_arguments() in UTF-8.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#if defined(_WIN32)

#include <filesystem>

#include "argument_writer.hpp"

/// @brief Passes on every argument after the program's name.
int wmain(int count, wchar_t** words)
{
    std::vector<std::string> arguments;
    for (int index = 1; index < count; ++index)
    {
        const std::u8string word = std::filesystem::path(words[index]).u8string();
        arguments.emplace_back(word.begin(), word.end());
    }
    return write_arguments(arguments);
}

#endif
