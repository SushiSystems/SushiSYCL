/**************************************************************************/
/* image_layout.hpp                                                       */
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
 * @file image_layout.hpp
 * @brief Defines the fields of format version 1 and how a field is stored.
 * @author Mustafa Garip
 * @see modules/foundation/device_image/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

/// @brief Holds what the reader and the writer share about the layout of an image.
namespace SushiSYCL::DeviceImage::Detail
{
    /// @brief Size of every field: a little-endian unsigned number or four characters.
    inline constexpr std::size_t K_FIELD_BYTES = 4;

    /// @brief Characters every image opens with.
    inline constexpr std::array<char, K_FIELD_BYTES> K_MAGIC{'S', 'Y', 'I', 'M'};

    /// @brief Fields every format version opens with: the magic and the version.
    inline constexpr std::size_t K_PREFIX_FIELDS = 2;

    /// @brief Fields of the header after the prefix: the flags and the target count.
    inline constexpr std::size_t K_HEADER_FIELDS = 2;

    /// @brief Fields of a target record: name offset, name size, kernel count, payload count.
    inline constexpr std::size_t K_TARGET_FIELDS = 4;

    /// @brief Fields of a kernel record: name offset, name size.
    inline constexpr std::size_t K_KERNEL_FIELDS = 2;

    /// @brief Fields of a payload record: kind, offset, size.
    inline constexpr std::size_t K_PAYLOAD_FIELDS = 3;

    /// @brief Flag that says the device code assumes every id fits in `int`.
    inline constexpr std::uint32_t K_FLAG_IDS_FIT_IN_INT = 1;

    /// @brief Holds the bytes of one field.
    using Field = std::array<std::byte, K_FIELD_BYTES>;

    /// @brief Returns the bytes that store @p value.
    [[nodiscard]] constexpr Field field_of_number(std::uint32_t value) noexcept
    {
        return {static_cast<std::byte>(value & 0xFFU), static_cast<std::byte>(value >> 8U & 0xFFU),
                static_cast<std::byte>(value >> 16U & 0xFFU), static_cast<std::byte>(value >> 24U)};
    }

    /// @brief Returns the number @p field stores.
    [[nodiscard]] constexpr std::uint32_t
    number_of_field(std::span<const std::byte, K_FIELD_BYTES> field) noexcept
    {
        return std::to_integer<std::uint32_t>(field[0]) |
               std::to_integer<std::uint32_t>(field[1]) << 8U |
               std::to_integer<std::uint32_t>(field[2]) << 16U |
               std::to_integer<std::uint32_t>(field[3]) << 24U;
    }

    /// @brief Returns the bytes that store @p characters.
    [[nodiscard]] constexpr Field
    field_of_characters(const std::array<char, K_FIELD_BYTES>& characters) noexcept
    {
        return {static_cast<std::byte>(characters[0]), static_cast<std::byte>(characters[1]),
                static_cast<std::byte>(characters[2]), static_cast<std::byte>(characters[3])};
    }

    /// @brief Returns the characters @p field stores.
    [[nodiscard]] constexpr std::array<char, K_FIELD_BYTES>
    characters_of_field(std::span<const std::byte, K_FIELD_BYTES> field) noexcept
    {
        return {std::to_integer<char>(field[0]), std::to_integer<char>(field[1]),
                std::to_integer<char>(field[2]), std::to_integer<char>(field[3])};
    }
} // namespace SushiSYCL::DeviceImage::Detail
