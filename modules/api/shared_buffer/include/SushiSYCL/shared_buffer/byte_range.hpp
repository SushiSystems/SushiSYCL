/**************************************************************************/
/* byte_range.hpp                                                         */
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
 * @file byte_range.hpp
 * @brief Names bytes of a buffer that follow each other.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <cstddef>

namespace SushiSYCL::Api
{
    /// @brief Names the bytes from one place of a buffer to another.
    struct ByteRange
    {
            std::size_t begin = 0; /**< Is the place of the first byte. */
            std::size_t end = 0;   /**< Is the place behind the last byte. */

            /// @brief Returns how many there are.
            [[nodiscard]] constexpr std::size_t size() const noexcept
            {
                return end - begin;
            }

            friend constexpr bool operator==(const ByteRange&, const ByteRange&) = default;
    };
} // namespace SushiSYCL::Api
