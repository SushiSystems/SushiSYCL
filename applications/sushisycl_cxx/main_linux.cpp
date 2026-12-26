/**************************************************************************/
/* main_linux.cpp                                                         */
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
 * @file main_linux.cpp
 * @brief Compiles C++ sources that hold SYCL kernels.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#if defined(__linux__)

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include "compile_program.hpp"

namespace
{
    /// @brief Returns the environment variable @p name, or an empty text when it is not set.
    std::string environment_variable(const char* name)
    {
        const char* const value = std::getenv(name);
        return value == nullptr ? "" : value;
    }

    /// @brief Returns the folder this program lies in.
    std::string program_folder()
    {
        std::error_code error;
        return std::filesystem::read_symlink("/proc/self/exe", error).parent_path().string();
    }
} // namespace

/// @brief Hands the arguments, the program's folder and the environment to the driver.
int main(int count, char** words)
{
    return SushiSYCL::Compiler::compile_program(
        std::vector<std::string>(words + (count > 0 ? 1 : 0), words + count), program_folder(),
        environment_variable, std::cout, std::cerr);
}

#endif
