/**************************************************************************/
/* ptx_loop_ends.hpp                                                      */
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
 * @file ptx_loop_ends.hpp
 * @brief Declares with_loop_ends, which writes the last branch of a loop as ptxas unrolls it.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    /**
     * @brief Returns @p ptx with each loop that ends once two numbers are equal written to go back
     *        while they differ.
     *
     * A loop whose predicate another line reads keeps that comparison. One that goes back while a
     * number differs from zero compares signed numbers. The code computes what it did.
     * @return Nothing when no loop changes.
     */
    [[nodiscard]] std::optional<std::string> with_loop_ends(std::string_view ptx);
} // namespace SushiSYCL::Compiler
