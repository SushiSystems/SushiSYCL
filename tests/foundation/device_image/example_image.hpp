/**************************************************************************/
/* example_image.hpp                                                      */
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
 * @file example_image.hpp
 * @brief Declares the example image of the module's README, as bytes and as values.
 * @author Mustafa Garip
 * @see modules/foundation/device_image/README.md
 */

#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include <SushiSYCL/device_image/image.hpp>

namespace ExampleImage
{
    using namespace std::string_view_literals;

    /// @brief The example's bytes, one line per row of the README's table.
    inline constexpr std::string_view K_BYTES = "SYIM"
                                                "\x01\0\0\0"
                                                "\x01\0\0\0"
                                                "\x01\0\0\0"
                                                "\x34\0\0\0\x10\0\0\0\x01\0\0\0\x01\0\0\0"
                                                "\x44\0\0\0\x09\0\0\0"
                                                "PTX \x50\0\0\0\x03\0\0\0"
                                                "nvidia_gpu_sm_86"
                                                "_ZTS4Fill"
                                                "\0\0\0"
                                                "abc"
                                                "\0\0\0\0\0\0\0\0\0\0\0\0\0"sv;

    /// @brief Returns the bytes of @p text.
    inline std::span<const std::byte> bytes_of(std::string_view text)
    {
        return std::as_bytes(std::span(text));
    }

    /// @brief Returns the example as the values its bytes hold.
    inline SushiSYCL::DeviceImage::Image values()
    {
        return {true,
                {{"nvidia_gpu_sm_86", {"_ZTS4Fill"}, {{{'P', 'T', 'X', ' '}, bytes_of("abc")}}}}};
    }
} // namespace ExampleImage
