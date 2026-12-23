/**************************************************************************/
/* argument_writer_linux.cpp                                              */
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
 * @file argument_writer_linux.cpp
 * @brief Hands the arguments of a Linux program to write_arguments().
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#if defined(__linux__)

#include "argument_writer.hpp"

/// @brief Passes on every argument after the program's name.
int main(int count, char** words)
{
    return write_arguments(std::vector<std::string>(words + 1, words + count));
}

#endif
