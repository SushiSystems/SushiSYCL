/**************************************************************************/
/* object_bytes.hpp                                                       */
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
 * @file object_bytes.hpp
 * @brief Declares the little-endian numbers of an object file in memory.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <concepts>
#include <cstddef>
#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    /// @brief Reads and replaces the fields of an object file; a read behind its end finds zeros.
    class ObjectBytes final
    {
        public:
            /// @brief Takes the bytes, which outlive this object.
            explicit ObjectBytes(std::string& bytes) noexcept : bytes_(bytes)
            {
            }

            /// @brief Returns the number of bytes.
            [[nodiscard]] std::size_t size() const noexcept
            {
                return bytes_.size();
            }

            /// @brief Returns the number at @p offset.
            template <std::unsigned_integral Number>
            [[nodiscard]] Number number_at(std::size_t offset) const noexcept
            {
                Number number = 0;
                for (std::size_t byte = 0; byte < sizeof(Number); ++byte)
                {
                    const unsigned char value =
                        offset + byte < bytes_.size() ? bytes_[offset + byte] : 0;
                    number = static_cast<Number>(number | Number{value} << (byte * K_BITS));
                }
                return number;
            }

            /// @brief Replaces the number at @p offset with @p number.
            /// @pre The file holds the whole field.
            template <std::unsigned_integral Number>
            void replace(std::size_t offset, Number number) noexcept
            {
                for (std::size_t byte = 0; byte < sizeof(Number); ++byte)
                {
                    bytes_[offset + byte] = static_cast<char>(number >> (byte * K_BITS));
                }
            }

            /// @brief Returns the @p size bytes at @p offset, fewer at the end of the file.
            [[nodiscard]] std::string_view text_at(std::size_t offset, std::size_t size) const
            {
                return offset < bytes_.size() ? std::string_view(bytes_).substr(offset, size)
                                              : std::string_view{};
            }

            /// @brief Appends @p contents at a multiple of @p alignment and returns their offset.
            std::size_t append(std::string_view contents, std::size_t alignment)
            {
                const std::size_t offset = (bytes_.size() + alignment - 1) / alignment * alignment;
                bytes_.reserve(offset + contents.size());
                bytes_.resize(offset, '\0');
                bytes_ += contents;
                return offset;
            }

        private:
            static constexpr std::size_t K_BITS = 8; /**< The bits of a byte. */

            std::string& bytes_; /**< The bytes of the file. */
    };
} // namespace SushiSYCL::Compiler
