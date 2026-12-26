/**************************************************************************/
/* integration_header.hpp                                                 */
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
 * @file integration_header.hpp
 * @brief Declares the header that puts a source's device image into its object.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    /// @brief Names the section of an object that holds the image of its source.
    inline constexpr std::string_view K_IMAGE_SECTION = ".syimage";

    /// @brief Returns the header of a host pass that runs before the image is known.
    ///
    /// The object gets the section `K_IMAGE_SECTION`, which says that it holds no image.
    [[nodiscard]] std::string reserved_image_header();

    /// @brief Returns the contents of that section for an object with the image @p image.
    [[nodiscard]] std::string image_section(std::string_view image);

    /**
     * @brief Returns the header of a host pass that writes an object after the image.
     *
     * The assembler copies the image into the object, so the front end holds none of its bytes.
     * @param image_path The image's file as a program in the front end's folder names it.
     * @param image_size The number of its bytes.
     */
    [[nodiscard]] std::string assembled_image_header(std::string_view image_path,
                                                     std::size_t image_size);

    /**
     * @brief Returns the header of a host pass whose output becomes an object later.
     *
     * The image's bytes stand in the output itself, since its file is deleted by then.
     * @param image_name The name of the image's file, which lies beside the header.
     */
    [[nodiscard]] std::string embedded_image_header(std::string_view image_name);
} // namespace SushiSYCL::Compiler
