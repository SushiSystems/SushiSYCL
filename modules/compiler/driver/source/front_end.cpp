/**************************************************************************/
/* front_end.cpp                                                          */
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
 * @file front_end.cpp
 * @brief Defines the command lines of the clang++ that compiles SYCL sources.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/front_end.hpp>

#include <cstddef>
#include <string_view>
#include <utility>

namespace SushiSYCL::Compiler
{
    FrontEnd::FrontEnd(std::string program) : program_(std::move(program))
    {
    }

    const std::string& FrontEnd::program() const noexcept
    {
        return program_;
    }

    bool FrontEnd::takes_msvc_options() const
    {
        const std::size_t separator = program_.find_last_of("/\\");
        std::string_view name = program_;
        name.remove_prefix(separator == std::string::npos ? 0 : separator + 1);
        const std::string_view stem = name.substr(0, name.rfind('.'));
        return stem == "cl" || stem == "clang-cl";
    }

    Command FrontEnd::host_pass(const std::vector<std::string>& arguments,
                                const std::vector<std::string>& macros) const
    {
        Command command{program_, {"-Xclang", "-fsycl-is-host"}, true};
        for (const std::string& macro : macros)
        {
            command.arguments.push_back("-D" + macro);
        }
        command.arguments.insert(command.arguments.end(), arguments.begin(), arguments.end());
        return command;
    }
} // namespace SushiSYCL::Compiler
