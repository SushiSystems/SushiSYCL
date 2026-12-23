/**************************************************************************/
/* library_location_windows.cpp                                           */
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
 * @file library_location_windows.cpp
 * @brief Defines the names and the locations of DLLs.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/library_location.hpp>

#if defined(_WIN32)

#include <cstddef>

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace SushiSYCL
{
    namespace
    {
        /// @brief Returns the module that holds @p address after applying @p flags to it, or null.
        HMODULE module_holding(const void* address, DWORD flags)
        {
            HMODULE module = nullptr;
            const BOOL found = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | flags,
                                                  static_cast<LPCWSTR>(address), &module);
            return found != FALSE ? module : nullptr;
        }
    } // namespace

    std::string library_file_name(std::string_view name)
    {
        return std::string(name) + ".dll";
    }

    std::filesystem::path library_holding(const void* address)
    {
        const HMODULE module =
            module_holding(address, GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT);
        if (module == nullptr)
        {
            return {};
        }
        std::wstring path(MAX_PATH, L'\0');
        while (true)
        {
            const DWORD length =
                GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
            if (length == 0)
            {
                return {};
            }
            if (length < path.size())
            {
                path.resize(length);
                return path;
            }
            path.resize(path.size() * 2);
        }
    }

    bool pin_library_holding(const void* address)
    {
        return module_holding(address, GET_MODULE_HANDLE_EX_FLAG_PIN) != nullptr;
    }
} // namespace SushiSYCL

#endif
