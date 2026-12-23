/**************************************************************************/
/* image_writer.hpp                                                       */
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
 * @file image_writer.hpp
 * @brief Declares the writer of device images.
 * @author Mustafa Garip
 * @see modules/foundation/device_image/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/device_image/image.hpp>

namespace SushiSYCL::DeviceImage
{
    /// @brief Names what writing an image came to.
    enum class ImageWriteStatus : std::uint8_t
    {
        Ok,            /**< The image was written. */
        EmptyName,     /**< A target or a kernel has no name. */
        DuplicateName, /**< Two targets, or two kernels of one target, share a name. */
        TooLarge,      /**< The image would not fit in 32-bit offsets. */
    };

    /// @brief Holds the outcome of write_image().
    struct ImageWriteResult
    {
            ImageWriteStatus status =
                ImageWriteStatus::Ok;     /**< Says whether `bytes` was written. */
            std::vector<std::byte> bytes; /**< Holds the image; empty unless the status is Ok. */
    };

    /**
     * @brief Writes @p image in the current format version.
     * @return The same bytes for every order of the targets and of the kernel names.
     */
    [[nodiscard]] ImageWriteResult write_image(Image image);
} // namespace SushiSYCL::DeviceImage
