/**************************************************************************/
/* compile_program.cpp                                                    */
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
 * @file compile_program.cpp
 * @brief Defines what `sushisycl++` does once its entry point has read the arguments.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#include "compile_program.hpp"

#include <ostream>

#include <SushiSYCL/driver/compile_driver.hpp>
#include <SushiSYCL/driver/system_process_runner.hpp>
#include <SushiSYCL/driver/text_file.hpp>
#include <SushiSYCL/host_target/host_target.hpp>

namespace SushiSYCL::Compiler
{
    int compile_program(const std::vector<std::string>& arguments,
                        const std::string& default_front_end, std::ostream& errors)
    {
        const HostTarget host;
        SystemProcessRunner runner;
        const CompileDriver driver({&host}, runner, read_text_file);

        const CompileOutcome outcome = driver.run(arguments, default_front_end);
        if (!outcome.problem.empty())
        {
            errors << "sushisycl++: error: " << outcome.problem << '\n';
        }
        return outcome.exit_code;
    }
} // namespace SushiSYCL::Compiler
