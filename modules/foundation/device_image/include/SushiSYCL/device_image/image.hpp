/**************************************************************************/
/* image.hpp                                                              */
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
 * @file image.hpp
 * @brief Declares what a device image holds: targets, their kernel names and their payloads.
 * @author Mustafa Garip
 * @see modules/foundation/device_image/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

/// @brief Holds the format of the device images a compiled source carries.
namespace SushiSYCL::DeviceImage
{
    /// @brief Version the writer writes and the newest one the reader reads.
    inline constexpr std::uint32_t K_FORMAT_VERSION = 1;

    /// @brief Alignment in bytes of every payload in an image, and of the memory holding the image.
    inline constexpr std::size_t K_IMAGE_ALIGNMENT = 16;

    /// @brief Four characters that tell the plugin of a target what a payload is.
    using PayloadKind = std::array<char, 4>;

    /// @brief Holds one block of device code; its bytes belong to the caller or to the image.
    struct Payload
    {
            PayloadKind kind{}; /**< Says what the bytes are. */
            std::span<const std::byte>
                bytes; /**< Holds the code; a zero byte follows it in an image. */
    };

    /// @brief Holds what one target of the compile line produced.
    struct ImageTarget
    {
            std::string_view name; /**< Names the target as the line spells it. */
            std::vector<std::string_view> kernel_names; /**< Names the kernels the payloads hold. */
            std::vector<Payload> payloads; /**< Lists the code, the preferred one first. */
    };

    /// @brief Holds the device code of one source; its names and bytes are views.
    struct Image
    {
            bool ids_fit_in_int = false;      /**< Says the code assumes every id fits in `int`. */
            std::vector<ImageTarget> targets; /**< Lists the targets the source was compiled for. */
    };
} // namespace SushiSYCL::DeviceImage
