/**************************************************************************/
/* main_windows.cpp                                                       */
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
 * @file main_windows.cpp
 * @brief Compiles C++ sources that hold SYCL kernels.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#if defined(_WIN32)

#include <cstddef>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "compile_program.hpp"

namespace
{
    /// @brief Returns UTF-8 @p text as UTF-16.
    std::wstring to_utf16(std::string_view text)
    {
        const int length = static_cast<int>(text.size());
        const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0);
        std::wstring wide(static_cast<std::size_t>(size), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, text.data(), length, wide.data(), size);
        return wide;
    }

    /// @brief Returns UTF-16 @p text as UTF-8.
    std::string to_utf8(std::wstring_view text)
    {
        const int length = static_cast<int>(text.size());
        const int size =
            WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0, nullptr, nullptr);
        std::string narrow(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, text.data(), length, narrow.data(), size, nullptr, nullptr);
        return narrow;
    }

    /// @brief Returns the environment variable @p name, or an empty text when it is not set.
    std::string environment_variable(const char* name)
    {
        const std::wstring wide_name = to_utf16(name);
        std::wstring value(GetEnvironmentVariableW(wide_name.c_str(), nullptr, 0), L'\0');
        value.resize(GetEnvironmentVariableW(wide_name.c_str(), value.data(),
                                             static_cast<DWORD>(value.size())));
        return to_utf8(value);
    }

    /// @brief Returns the folder this program lies in, with forward slashes.
    std::string program_folder()
    {
        // The longest path Windows has.
        std::wstring path(32768, L'\0');
        path.resize(
            GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())));
        const std::filesystem::path folder = std::filesystem::path(path).parent_path();
        return to_utf8(folder.generic_wstring());
    }
} // namespace

/// @brief Hands the arguments, the program's folder and the environment to the driver.
int wmain(int count, wchar_t** words)
{
    std::vector<std::string> arguments;
    for (int index = 1; index < count; ++index)
    {
        arguments.push_back(to_utf8(words[index]));
    }
    return SushiSYCL::Compiler::compile_program(arguments, program_folder(), environment_variable,
                                                std::cerr);
}

#endif
