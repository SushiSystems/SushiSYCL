/**************************************************************************/
/* library_location_linux.cpp                                             */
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
 * @file library_location_linux.cpp
 * @brief Defines the names and the locations of shared objects.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/library_location.hpp>

#if defined(__linux__)

#include <system_error>

#include <dlfcn.h>

namespace SushiSYCL
{
    std::string library_file_name(std::string_view name)
    {
        return "lib" + std::string(name) + ".so";
    }

    std::filesystem::path library_holding(const void* address)
    {
        Dl_info info{};
        if (dladdr(address, &info) == 0 || info.dli_fname == nullptr)
        {
            return {};
        }
        std::error_code error;
        std::filesystem::path path = std::filesystem::absolute(info.dli_fname, error);
        return error ? std::filesystem::path() : path;
    }

    bool pin_library_holding(const void* address)
    {
        Dl_info info{};
        if (dladdr(address, &info) == 0 || info.dli_fname == nullptr)
        {
            return false;
        }
        void* const handle = dlopen(info.dli_fname, RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE);
        if (handle == nullptr)
        {
            return false;
        }
        dlclose(handle);
        return true;
    }
} // namespace SushiSYCL

#endif
