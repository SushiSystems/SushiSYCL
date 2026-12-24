/**************************************************************************/
/* front_end_jobs.hpp                                                     */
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
 * @file front_end_jobs.hpp
 * @brief Declares the reader of the jobs clang++ prints for a compile line.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Compiler
{
    /**
     * @brief Returns the arguments of each front-end job in what `clang++ -###` printed.
     *
     * A job's arguments start after its `-cc1`. The jobs of other tools are left out.
     */
    [[nodiscard]] std::vector<std::vector<std::string>> front_end_jobs(std::string_view printed);
} // namespace SushiSYCL::Compiler
