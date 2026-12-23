/**************************************************************************/
/* dynamic_library_linux.cpp                                              */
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
 * @file dynamic_library_linux.cpp
 * @brief Defines the loaded library over dlopen.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

#if defined(__linux__)

#include <utility>

#include <dlfcn.h>

namespace SushiSYCL
{
    OpenedLibrary DynamicLibrary::open(const std::filesystem::path& file)
    {
        void* const handle = dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (handle == nullptr)
        {
            const char* const problem = dlerror();
            return {std::nullopt, problem == nullptr ? "dlopen gave no reason" : problem};
        }
        return {DynamicLibrary(handle), {}};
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
            dlclose(handle_);
        }
    }

    void* DynamicLibrary::symbol(const char* name) const noexcept
    {
        return dlsym(handle_, name);
    }
} // namespace SushiSYCL

#endif
