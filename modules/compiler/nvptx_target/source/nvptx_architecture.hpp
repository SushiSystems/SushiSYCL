/**************************************************************************/
/* nvptx_architecture.hpp                                                 */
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
 * @file nvptx_architecture.hpp
 * @brief Declares the NVIDIA architectures a line can name.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#pragma once

#include <string_view>

namespace SushiSYCL::Compiler
{
    /// @brief Holds what a pass needs to know about one architecture.
    struct NvptxArchitecture
    {
            std::string_view target_name; /**< Names it on a compile line. */
            std::string_view processor;   /**< Names it to clang and `ptxas`. */
            std::string_view ptx_feature; /**< Chooses the version of the PTX. */
            std::string_view cuda_macro;  /**< Tells a source the architecture, as DPC++ does. */
    };

    /// @brief Returns the architecture @p target_name names, or null for another name.
    [[nodiscard]] const NvptxArchitecture*
    find_nvptx_architecture(std::string_view target_name) noexcept;
} // namespace SushiSYCL::Compiler
