/**************************************************************************/
/* dynamic_library_windows.cpp                                            */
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
 * @file dynamic_library_windows.cpp
 * @brief Defines the loaded library over LoadLibraryExW.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

#if defined(_WIN32)

#include <system_error>
#include <utility>

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace SushiSYCL
{
    OpenedLibrary DynamicLibrary::open(const std::filesystem::path& file)
    {
        const DWORD search =
            file.is_absolute() ? LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS
                               : LOAD_LIBRARY_SEARCH_SYSTEM32;
        // A damaged file otherwise opens a message box and waits for a click.
        DWORD earlier_mode = 0;
        const BOOL is_quiet = SetThreadErrorMode(SEM_FAILCRITICALERRORS, &earlier_mode);
        const HMODULE module = LoadLibraryExW(file.c_str(), nullptr, search);
        const DWORD error = GetLastError();
        if (is_quiet != FALSE)
        {
            SetThreadErrorMode(earlier_mode, nullptr);
        }
        if (module == nullptr)
        {
            return {std::nullopt, std::system_category().message(static_cast<int>(error))};
        }
        return {DynamicLibrary(module), {}};
    }

    DynamicLibrary::DynamicLibrary(void* handle) noexcept : handle_(handle)
    {
    }

    DynamicLibrary::DynamicLibrary(DynamicLibrary&& other) noexcept
        : handle_(std::exchange(other.handle_, nullptr))
    {
    }

    DynamicLibrary& DynamicLibrary::operator=(DynamicLibrary&& other) noexcept
    {
        std::swap(handle_, other.handle_);
        return *this;
    }

    DynamicLibrary::~DynamicLibrary()
    {
        if (handle_ != nullptr)
        {
            FreeLibrary(static_cast<HMODULE>(handle_));
        }
    }

    void* DynamicLibrary::symbol(const char* name) const noexcept
    {
        return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(handle_), name));
    }
} // namespace SushiSYCL

#endif
