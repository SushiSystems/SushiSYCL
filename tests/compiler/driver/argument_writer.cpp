/**************************************************************************/
/* argument_writer.cpp                                                    */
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
 * @file argument_writer.cpp
 * @brief Defines what the program the process runner's tests start does with its arguments.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include "argument_writer.hpp"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>

#include <SushiSYCL/driver/response_file.hpp>
#include <SushiSYCL/driver/system_file_store.hpp>

int write_arguments(const std::vector<std::string>& arguments)
{
    const std::vector<std::string> words =
        SushiSYCL::Compiler::expand_response_files(
            arguments,
            [](const std::string& path)
            {
                return SushiSYCL::Compiler::SystemFileStore().read(path);
            })
            .arguments;
    if (words.size() < 2)
    {
        return 99;
    }
    if (words[1] == "late")
    {
        std::this_thread::sleep_for(std::chrono::seconds(30));
        return 0;
    }
    std::ofstream file(std::filesystem::path(std::u8string(words[0].begin(), words[0].end())),
                       std::ios::binary);
    for (std::size_t index = 2; index < words.size(); ++index)
    {
        file << words[index] << '\0';
    }
    std::cerr << "wrote " << words.size() - 2 << " argument(s)";
    return std::stoi(words[1]);
}
