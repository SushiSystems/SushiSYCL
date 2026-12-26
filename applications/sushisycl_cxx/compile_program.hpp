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

#include <SushiSYCL/driver/driver_settings.hpp>

namespace SushiSYCL::Compiler
{
    /**
     * @brief Compiles as @p arguments say and returns the exit code of the program.
     * @param arguments The arguments after the program's name, in UTF-8.
     * @param program_folder The folder that holds `sushisycl.toml` and the device headers.
     * @param read_variable Reads the environment variables that come before the file.
     * @param output Takes what the line asked to see, such as the names a list stands for.
     * @param errors Takes the line that says why no compiler ran, and notes.
     */
    [[nodiscard]] int compile_program(const std::vector<std::string>& arguments,
                                      const std::string& program_folder,
                                      const VariableReader& read_variable, std::ostream& output,
                                      std::ostream& errors);
} // namespace SushiSYCL::Compiler
