/**************************************************************************/
/* compile_outcome.hpp                                                    */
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
 * @file compile_outcome.hpp
 * @brief Declares what a compile line came to.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <utility>

namespace SushiSYCL::Compiler
{
    /// @brief Holds the result of one compile line.
    struct CompileOutcome
    {
            int exit_code = 0;   /**< What `sushisycl++` exits with. */
            std::string problem; /**< One line for the user; empty when a compiler ran. */
            std::string note; /**< One line of advice about a line that compiled; may be empty. */
            std::string messages; /**< What a compiler wrote that the user has not seen. */
            std::string output;   /**< What the line asked for on the standard output. */

            /// @brief Returns whether the line goes no further.
            [[nodiscard]] bool is_stopped() const noexcept
            {
                return exit_code != 0 || !problem.empty();
            }
    };

    /// @brief Returns the outcome of a line that is not compiled further because of @p problem.
    [[nodiscard]] inline CompileOutcome refuse(std::string problem)
    {
        return {1, std::move(problem), {}, {}, {}};
    }
} // namespace SushiSYCL::Compiler
