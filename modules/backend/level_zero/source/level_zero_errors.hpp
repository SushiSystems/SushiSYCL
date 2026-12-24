/**************************************************************************/
/* level_zero_errors.hpp                                                  */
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
 * @file level_zero_errors.hpp
 * @brief Declares how a failed call of Level Zero is told.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <SushiSYCL/dynamic_library/named_function.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Returns what @p error, the result of the call @p name, means, and logs a failure.
    [[nodiscard]] Status checked(const char* name, int error);

    /// @brief Calls @p function with @p arguments and logs a failure under its name.
    template <typename Signature, typename... Arguments>
    [[nodiscard]] Status call(const NamedFunction<Signature>& function, Arguments... arguments)
    {
        return checked(function.name(), function(arguments...));
    }
} // namespace SushiSYCL::LevelZeroBackend
