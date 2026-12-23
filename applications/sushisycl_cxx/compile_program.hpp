/**************************************************************************/
/* compile_program.hpp                                                    */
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
 * @file compile_program.hpp
 * @brief Declares what `sushisycl++` does once its entry point has read the arguments.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace SushiSYCL::Compiler
{
    /**
     * @brief Builds the target table and compiles as @p arguments say.
     * @param arguments The arguments after the program's name, in UTF-8.
     * @param default_front_end The value of `SY_FRONT_END`; empty when it is not set.
     * @param errors Takes the line that says why no compiler ran.
     * @return The exit code of the program.
     */
    [[nodiscard]] int compile_program(const std::vector<std::string>& arguments,
                                      const std::string& default_front_end, std::ostream& errors);
} // namespace SushiSYCL::Compiler
