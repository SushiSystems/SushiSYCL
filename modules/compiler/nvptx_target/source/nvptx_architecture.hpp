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

#include <cstdint>
#include <string>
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
            std::uint64_t number;         /**< Is its `architecture_number`. */
    };

    /// @brief Returns the architecture @p target_name names, generic or not, or null for another
    /// name.
    [[nodiscard]] const NvptxArchitecture*
    find_nvptx_architecture(std::string_view target_name) noexcept;

    /**
     * @brief Returns the name of the target whose code runs best on the GPU numbered @p gpu.
     * @return A generic name for a GPU of a newer generation than any architecture here, and an
     *         empty one for a GPU older than all of them or of another vendor.
     */
    [[nodiscard]] std::string nvptx_target_for(std::uint64_t gpu);

    /// @brief Returns whether the target @p target_name leaves its PTX to the driver of the GPU.
    [[nodiscard]] bool is_generic_nvptx_target(std::string_view target_name) noexcept;
} // namespace SushiSYCL::Compiler
