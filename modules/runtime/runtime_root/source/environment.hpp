/**************************************************************************/
/* environment.hpp                                                        */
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
 * @file environment.hpp
 * @brief Declares the reading of an environment variable.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#pragma once

#include <string>

namespace SushiSYCL::Runtime
{
    /// @brief Returns the value of the environment variable @p name, or an empty string without one.
    [[nodiscard]] std::string read_variable(const char* name);
} // namespace SushiSYCL::Runtime
