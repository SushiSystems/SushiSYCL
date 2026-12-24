/**************************************************************************/
/* ptx_entries.hpp                                                        */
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
 * @file ptx_entries.hpp
 * @brief Declares the search for kernels in PTX.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Returns the names of the entries @p ptx defines, in order.
    [[nodiscard]] std::vector<std::string> ptx_entries(std::string_view ptx);
} // namespace SushiSYCL::Compiler
