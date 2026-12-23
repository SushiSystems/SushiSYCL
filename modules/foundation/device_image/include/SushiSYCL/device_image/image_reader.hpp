/**************************************************************************/
/* image_reader.hpp                                                       */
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
 * @file image_reader.hpp
 * @brief Declares the reader of device images.
 * @author Mustafa Garip
 * @see modules/foundation/device_image/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <SushiSYCL/device_image/image.hpp>

namespace SushiSYCL::DeviceImage
{
    /// @brief Names what reading an image came to.
    enum class ImageReadStatus : std::uint8_t
    {
        Ok,                 /**< The image was read. */
        NotAnImage,         /**< The bytes do not open with the magic of a device image. */
        UnsupportedVersion, /**< The image has a format version this reader does not know. */
        Malformed,          /**< The image breaks a rule of its format version. */
    };

    /// @brief Holds the outcome of read_image().
    struct ImageReadResult
    {
            ImageReadStatus status =
                ImageReadStatus::NotAnImage; /**< Says whether `image` was read. */
            std::uint32_t format_version =
                0;       /**< Holds the version the bytes name, 0 without one. */
            Image image; /**< Views the bytes; empty unless the status is Ok. */
    };

    /**
     * @brief Reads a device image without copying its names or its payloads.
     * @param bytes The whole image; it outlives the returned views.
     * @return The names of each list in ascending byte order.
     */
    [[nodiscard]] ImageReadResult read_image(std::span<const std::byte> bytes);
} // namespace SushiSYCL::DeviceImage
