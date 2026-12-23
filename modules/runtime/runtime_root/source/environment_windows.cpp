/**************************************************************************/
/* environment_windows.cpp                                                */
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
 * @file environment_windows.cpp
 * @brief Defines the reading of an environment variable over GetEnvironmentVariableA.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#include "environment.hpp"

#if defined(_WIN32)

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace SushiSYCL::Runtime
{
    std::string read_variable(const char* name)
    {
        std::string value;
        DWORD needed = GetEnvironmentVariableA(name, nullptr, 0);
        // The variable may grow between the two calls, so the size is asked again until it fits.
        while (needed > value.size())
        {
            value.resize(needed);
            needed = GetEnvironmentVariableA(name, value.data(), needed);
        }
        value.resize(needed);
        return value;
    }
} // namespace SushiSYCL::Runtime

#endif
